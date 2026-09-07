/***************************************************************************
 *
 * Copyright 2015-2020 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <nuttx/config.h>
#undef __INCLUDE_NUTTX_LIST_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <mqueue.h>
#include <nuttx/mm/gran.h>
#include <nuttx/pthread.h>
#include "cmsis_os.h"
#include "cmsis_os2.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "fcntl.h"
#include "strings.h"
#include "hal_trace.h"
#include "nuttx/irq.h"
#include <time.h>
#include "nuttx/signal.h"
#include "hal_sleep.h"
#include "hal_location.h"
#include "hal_wdt.h"
#include <nuttx/mqueue.h>
#include <nuttx/kthread.h>
#include <nuttx/arch.h>
#include <nuttx/init.h>
#include <debug.h>
#include <hal_timer.h>
#include <nuttx/version.h>

typedef void (*IRQHandler_t) (void);

#ifndef  CHIP_A7_DSP
#if defined(CONFIG_DRIVERS_IEEE80211)
#ifdef KEY_FRAME_FILTER
SRAM_BSS_LOC static uint32_t bh_stack[0x1800/4];
#else
SRAM_BSS_LOC static uint32_t bh_stack[0x1000/4];
#endif
SRAM_BSS_LOC static uint32_t netwq_stack[0x2800/4];
SRAM_BSS_LOC static uint32_t tasklet_stack[0x2000/4];
#endif
#if defined(CONFIG_AUDIO)
SRAM_BSS_LOC static uint32_t af_stack[0x2000/4];
#endif
#if defined(CONFIG_USE_BES_BT_STACK)
SRAM_BSS_LOC static uint32_t inter_stack[0x1800/4];
SRAM_BSS_LOC static uint32_t btmain_stack[0x1800/4];
#endif
#endif

#ifndef CONFIG_MAX_TASKS
#define CONFIG_MAX_TASKS 128
#endif

extern void up_backtrace_init_code_regions(void **regions);
void print_backtrace()
{
#if 0
    register uint32_t sp asm("sp");
    uint32_t SP = sp;
    hal_trace_print_backtrace(SP, 2048, 25);
#endif
}

void trace_enable_early()
{
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#elif (DEBUG_PORT == 2)
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
    //hal_iomux_set_analog_i2c();
#elif (DEBUG_PORT == 3)
    hal_iomux_set_uart2();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART2);
#endif
}

int up_irq_handler(int irq, FAR void *context, FAR void *arg)
{

#ifndef CHIP_A7_DSP 
    //TRACE(1,"up_irq_handler irq=%d, handler=0x%x\n", irq,arg);
    IRQHandler_t irqhandler = (IRQHandler_t)arg;
#if defined(CONFIG_SMP)
    if ((get_cpu_id() == 1) && (irq == MCU2CP_DONE_IRQn+NVIC_USER_IRQ_OFFSET || irq == CP2MCU_DATA_IRQn+NVIC_USER_IRQ_OFFSET))
    {
        //TRACE("up_irq_handler CP irq=%d \n", irq);
        irqhandler = (IRQHandler_t)NVIC_GetVector(irq - NVIC_USER_IRQ_OFFSET + 2);
    }
    else if (irq == MCU2CP_DONE_IRQn+NVIC_USER_IRQ_OFFSET || irq == CP2MCU_DATA_IRQn+NVIC_USER_IRQ_OFFSET)
        ;//TRACE("up_irq_handler irq=%d \n", irq);
#endif
    if (irqhandler)
        irqhandler();
    else
        serr("Wrong Irq EXIT:%d \n", irq);
#endif
    return 0;
}

void hal_wdt_set_nuttx_irq_callback(enum HAL_WDT_ID_T id, xcpt_t handler, void *arg)
{
    //NVIC_SetIRQ31_Private(WDT_IRQn, arg);
    NVIC_SetVector(WDT_IRQn, (uint32_t)handler);
    NVIC_SetPriority(WDT_IRQn, IRQ_PRIORITY_REALTIME);
    NVIC_ClearPendingIRQ(WDT_IRQn);
    NVIC_EnableIRQ(WDT_IRQn);
}


int osGetThreadIntId (void) {
    return gettid();
}

struct pthredhash_s
{
  osThreadId thread_def;       /* TCB assigned to this PID */
  pid_t pid;                   /* The full PID value */
};

struct pthredhash_s g_pthreadhash[CONFIG_MAX_TASKS]={0};

#include <nuttx/sched.h>
#include <nuttx/kmalloc.h>
#define USE_PTHREAD_PORTING 1

#if USE_PTHREAD_PORTING
void term_handler(int sig)
{
    int exit_value;
    _warn("got sig:%d, pid:%d, tid:%d exited\n",sig, getpid(),gettid());
    pthread_exit(&exit_value);
}
static void pthread_proxy(void * thread)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)thread;
    sinfo("thread name:%s, thread=%d, pid=%d, tid=%d\n",thread_def->name,thread_def->thread,getpid(),gettid());
    pthread_setname_np(thread_def->thread,thread_def->name);
    signal(SIGTERM, term_handler);

    int lk = int_lock_global();
    for (int i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        if (g_pthreadhash[i].pid == 0)
        {
            g_pthreadhash[i].pid = gettid();
            g_pthreadhash[i].thread_def = thread_def;
            break;
        }
    }
    int_unlock_global(lk);
    thread_def->start_routine(thread_def->argument);
}
#else
static int main_proxy(int argc, char *argv[])
{
    osThreadDef_t *thread_def  = (osThreadDef_t *)((uintptr_t)strtoul(argv[2], NULL, 0));
    swarn("thread name:%s, thread=0x%x, pid=%d\n",thread_def->name,thread_def->thread,gettid());
    int lk = int_lock_global();
    for (int i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        if (g_pthreadhash[i].pid == 0)
        {
            g_pthreadhash[i].pid = gettid();
            g_pthreadhash[i].thread_def = thread_def;
            break;
        }
    }
    int_unlock_global(lk);
    thread_def->start_routine(thread_def->argument);
    return 0;
}
#endif

osThreadId osThreadCreateExt(osThreadDef_t *thread_def, void *argument, int arg2)
{
    return osThreadCreate(thread_def,argument);
}

#if !USE_PTHREAD_PORTING
#if (WIFI_STACK_VER == 2)

SRAM_BSS_LOC static uint32_t  rwnx_cfgrwnx_heap[0x1000/4];
SRAM_BSS_LOC static uint32_t  rwnx_wpa_heap[0x1000/8];
SRAM_BSS_LOC static uint32_t  rwnx_wifi_event_heap[0x1000/4];

static pthread_t rwnx_cfgrwnx_task;
static pthread_t rwnx_wpa_task;
static pthread_t rwnx_wifi_event_task;
static pthread_t rwnx_net_tasklet_task;
static pthread_t rwnx_net_wq;
static int rwnx_task_idx[4] = {0,0,0,0};

static int pthread_main_proxy(pid_t pid, osThreadDef_t *thread_def)
{
    int lk = int_lock_global(), i;

    for (i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        if (g_pthreadhash[i].pid == 0)
        {
            g_pthreadhash[i].pid = pid;
            g_pthreadhash[i].thread_def = thread_def;
            break;
        }
    }
    int_unlock_global(lk);

    return 0;
}

osThreadId osThreadCreateWithPthread (osThreadDef_t *thread_def, void *argument)
{
    swarn("thread name:%s\n",thread_def->name);
    pthread_attr_t attr = {0};
    struct sched_param sparam;
    pthread_t *pthread = NULL;

    thread_def->mutex = zalloc(sizeof(pthread_mutex_t));
    thread_def->cond = zalloc(sizeof(pthread_cond_t));
    pthread_mutex_init((pthread_mutex_t *)(thread_def->mutex), NULL);
    pthread_cond_init((pthread_cond_t *)(thread_def->cond),NULL);
    pthread_attr_init(&attr);
    thread_def->argument = argument;
    attr.priority = thread_def->priority;
    attr.stacksize = thread_def->stacksize;

    sparam.sched_priority = thread_def->priority;
    pthread_attr_setschedparam(&attr, &sparam);

#ifndef  CHIP_A7_DSP
#if defined(CONFIG_DRIVERS_IEEE80211)

    if (strncmp("cfgrwnx", thread_def->name, strlen("cfgrwnx")) == 0 )
    {
        pthread_attr_setstack(&attr, (void *)rwnx_cfgrwnx_heap, thread_def->stacksize);
        pthread = &rwnx_cfgrwnx_task;
    }
    else if (strncmp("WPA", thread_def->name, strlen("WPA")) == 0 )
    {
        pthread_attr_setstack(&attr, (void *)rwnx_wpa_heap, thread_def->stacksize);
        pthread = &rwnx_wpa_task;
    }
    else if (strncmp("wifi_event", thread_def->name, strlen("wifi_event")) == 0 )
    {
        pthread_attr_setstack(&attr, (void *)rwnx_wifi_event_heap, thread_def->stacksize);
        pthread = &rwnx_wifi_event_task;
    }
    else if (strncmp("net_tasklet", thread_def->name, strlen("net_tasklet")) == 0 )
    {
        thread_def->priority = CONFIG_BES_WIFI_TASKS_PRIORITY;
        pthread_attr_setstack(&attr, (void *)tasklet_stack, thread_def->stacksize);
        pthread = &rwnx_net_tasklet_task;
        rwnx_task_idx[0] = 1;
        rwnx_task_idx[1] = 0;
    }
    else if (strncmp("net_wq", thread_def->name, strlen("net_wq")) == 0 )
    {
        thread_def->priority = CONFIG_BES_WIFI_TASKS_PRIORITY;
        pthread_attr_setstack(&attr, (void *)netwq_stack, thread_def->stacksize);
        pthread = &rwnx_net_wq;
        rwnx_task_idx[2] = 1;
        rwnx_task_idx[3] = 0;
    }else
#endif
#endif
    {
        attr.stackaddr = NULL;
    }
#ifdef CONFIG_STACK_COLORATION
extern void arm_stack_color(FAR void *stackbase, size_t nbytes);
    if (attr.stackaddr != NULL)
    {
        arm_stack_color((FAR void *)attr.stackaddr, attr.stacksize);
    }
#endif /* CONFIG_STACK_COLORATION */

    int ret = OK;

    /* Create the task */
    ret = pthread_create(pthread, &attr, thread_def->start_routine, thread_def->argument);
    if (ret < OK)
    {
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
        return NULL;
    }
    pthread_setname_np(*pthread, thread_def->name);
    pthread_main_proxy(*pthread, thread_def);

    if (strncmp("net_tasklet", thread_def->name, strlen("net_tasklet")) == 0 )
    {
        rwnx_task_idx[1] = *pthread;
    }
    else if (strncmp("net_wq", thread_def->name, strlen("net_wq")) == 0 )
    {
        rwnx_task_idx[3] = *pthread;
    }

    thread_def->thread = ret;

    return (osThreadId)thread_def;
}
#endif /* WIFI_STACK_VER == 2) */
#endif

osThreadId osThreadCreate (osThreadDef_t *thread_def, void *argument)
{
#if !USE_PTHREAD_PORTING
#if (WIFI_STACK_VER == 2)
    if (!strncmp("WPA", thread_def->name, strlen("cfgrwnx")) ||
        !strncmp("cfgrwnx", thread_def->name, strlen("cfgrwnx")) ||
        !strncmp("wifi_event", thread_def->name, strlen("wifi_event")) ||
        !strncmp("net_tasklet", thread_def->name, strlen("net_tasklet")) ||
        !strncmp("net_wq", thread_def->name, strlen("net_wq")))
    {
        return osThreadCreateWithPthread(thread_def,argument);
    }
#endif
#endif
    int ret;
    swarn("thread name:%s\n",thread_def->name);
    pthread_attr_t attr = {0};
    thread_def->mutex = zalloc(sizeof(pthread_mutex_t));
    thread_def->cond = zalloc(sizeof(pthread_cond_t));
    pthread_mutex_init((pthread_mutex_t *)(thread_def->mutex), NULL);
    pthread_cond_init((pthread_cond_t *)(thread_def->cond),NULL);
    pthread_attr_init(&attr);
    thread_def->argument = argument;
    attr.priority = thread_def->priority;
    attr.stacksize = thread_def->stacksize;
#ifndef  CHIP_A7_DSP
#if defined(CONFIG_DRIVERS_IEEE80211)
    if (strncmp("cw1200_bh", thread_def->name, strlen("cw1200_bh")) == 0 )
    {
        attr.stackaddr = (void *)bh_stack;
        thread_def->priority = CONFIG_BES_WIFI_TASKS_PRIORITY;
    }
    else if (strncmp("net_wq", thread_def->name, strlen("net_wq")) == 0)
    {
        attr.stackaddr = (void *)netwq_stack;
        thread_def->priority = CONFIG_BES_WIFI_TASKS_PRIORITY;
    }
    else if (strncmp("net_tasklet", thread_def->name, strlen("net_tasklet")) == 0 )
    {
        attr.stackaddr = (void *)tasklet_stack;
        thread_def->priority = CONFIG_BES_WIFI_TASKS_PRIORITY;
    }else
#endif
#if defined(CONFIG_USE_BES_BT_STACK)
    if (strncmp("bes_bt_main", thread_def->name, strlen("bes_bt_main")) == 0 )
    {
        attr.stackaddr = (void *)btmain_stack;
    }
    else if (strncmp("intersys_rx_thread", thread_def->name, strlen("intersys_rx_thread")) == 0 )
    {
        attr.stackaddr = (void *)inter_stack;
    }else
#endif
#if defined(CONFIG_AUDIO)
    if (strncmp("audio_flinger", thread_def->name, strlen("audio_flinger")) == 0 )
    {
        attr.stackaddr = (void *)af_stack;
    }
    else
#endif
#endif
    {
        attr.stackaddr = NULL;
    }
#ifdef CONFIG_STACK_COLORATION
extern void arm_stack_color(FAR void *stackbase, size_t nbytes);
       if (attr.stackaddr != NULL)
	{
		arm_stack_color((FAR void *)attr.stackaddr, attr.stacksize);
	}
#endif /* CONFIG_STACK_COLORATION */
#if 0//defined(CONFIG_SMP)
    if (strncmp("cw1200_bh",thread_def->name,8) == 0 ||
        strncmp("wifi_event",thread_def->name,10) == 0 ||
        strncmp("bes_netdev_wq",thread_def->name,10) == 0 ||
        strncmp("net_wq",thread_def->name,6) == 0)
        attr.affinity = 2;
#endif
#if USE_PTHREAD_PORTING
    ret = pthread_create((pthread_t *)&(thread_def->thread),&attr,pthread_proxy,thread_def);
    swarn("thread name:%s, thread=%d,ret=%d, stackaddr:%x\n",thread_def->name,thread_def->thread,ret,attr.stackaddr);
    if (ret != OK)
        serr("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
#else
    void *argv[3];
    char arg1[16];

    snprintf(arg1, 16, "0x%" PRIxPTR, (uintptr_t)thread_def);

    argv[0] = "";
    argv[1] = arg1;
    argv[2] = NULL;

    /* Create the task */

    ret = kthread_create_with_stack(thread_def->name, thread_def->priority, attr.stackaddr, attr.stacksize, main_proxy, (char *const*)argv);
    if (ret < OK)
      {
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
        return NULL;
      }

    thread_def->thread = ret;
#endif
    return (osThreadId)thread_def;
}

osThreadId osThreadGetId (void)
{
    int pid = gettid();
    osThreadId thread_def = NULL;
    int lk = int_lock_global();
    for (int i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        //sinfo("%d:pid=%d  -- pid=%d,thread_def=0x%x",i,pid,g_pthreadhash[i].pid,g_pthreadhash[i].thread_def);
        if (g_pthreadhash[i].pid == pid)
        {
            thread_def = g_pthreadhash[i].thread_def;
            break;
        }
    }
    int_unlock_global(lk);
    return thread_def;
}

static osThreadId osThreadGetId2 (int pid)
{
    osThreadId thread_def = NULL;
    int lk = int_lock_global();
    for (int i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        //sinfo("%d:pid=%d  -- pid=%d,thread_def=0x%x",i,pid,g_pthreadhash[i].pid,g_pthreadhash[i].thread_def);
        if (g_pthreadhash[i].pid == pid)
        {
            thread_def = g_pthreadhash[i].thread_def;
            break;
        }
    }
    int_unlock_global(lk);
    return thread_def;
}

osStatus osThreadTerminate (osThreadId thread_id)
{
    void *value;
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    int ret = pthread_kill((pthread_t)thread_def->thread, SIGTERM);
    int ret2 = pthread_join((pthread_t)thread_def->thread, &value);
    swarn("osThreadTerminate kill ret=%d, join ret:%d\n",ret, ret2);
    int lk = int_lock_global();
    for (int i = 0; i< CONFIG_MAX_TASKS; i++)
    {
        if (g_pthreadhash[i].pid == thread_def->thread)
        {
            g_pthreadhash[i].pid = 0;
            break;
        }
    }
    free(thread_def->mutex);
    free(thread_def->cond);
    thread_def->mutex = NULL;
    thread_def->cond = NULL;
    int_unlock_global(lk);
#if !USE_PTHREAD_PORTING
    /* Thread that created with kthread_create should be deleted by nxtask_delete. */
    if (ret == EINVAL) {
        ret = nxtask_delete(thread_def->thread);
    }
#endif
    return ret;
}

void osThreadExitPub (void) {
    int exit_value;
#if USE_PTHREAD_PORTING
    pthread_exit(&exit_value);
#else
    exit(EXIT_SUCCESS);
#endif
}

__NO_RETURN void osThreadExit (void) {
    int exit_value;
#if USE_PTHREAD_PORTING
    pthread_exit(&exit_value);
#else
    exit(EXIT_SUCCESS);
#endif
}

/// Get name of a thread. TODO
const char *osThreadGetName (osThreadId thread_id)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    if (thread_def == NULL || (int)thread_def == -1)
        return NULL;
    return thread_def->name;
}

osStatus osThreadYield (void)
{
    pthread_yield();
    return OK;
}

osStatus osThreadSetPriority (osThreadId thread_id, osPriority priority)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    return pthread_setschedprio((pthread_t)thread_def->thread,priority);
}

osPriority osThreadGetPriority (osThreadId thread_id)
{
    int policy = 0;
    struct sched_param param = {0};
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    pthread_getschedparam((pthread_t)thread_def->thread,&policy,&param);
    return param.sched_priority;
}

#ifdef RTOS
osStatus osDelay (uint32_t millisec)
{
    if (in_isr() || !OSINIT_OS_READY())
        hal_sys_timer_delay(MS_TO_TICKS(millisec));
    else
        usleep(millisec*1000);
    return 0;
}
#endif

static void timer_sighandler(union sigval value)
{
    osTimerDef_t *timer_def = (osTimerDef_t *)value.sival_ptr;
    sinfo("timer_sighandler timerid=0x%x,ptimer=0x%x\n",(unsigned int)timer_def->timerid,(unsigned int)timer_def->ptimer);
    timer_def->ptimer(timer_def->argument);
}

osTimerId osTimerCreate (osTimerDef_t *timer_def, os_timer_type type, void *argument)
{
    int ret;
    timer_t *timerid = zalloc(sizeof(timer_t));
    struct sigevent ev = {0,};
    /* Create a POSIX timer */
    ev.sigev_notify            = SIGEV_THREAD;
    ev.sigev_signo             = SIGALRM;
    ev.sigev_value.sival_ptr   = (osTimerDef_t *)timer_def;
    ev.sigev_notify_function = timer_sighandler;
    ret = timer_create(CLOCK_REALTIME, &ev, timerid);
    sinfo("osTimerCreate  ret=%d,timerid=0x%x,ptimer=0x%x\n",ret,(unsigned int)*timerid,(unsigned int)timer_def->ptimer);
    timer_def->type = type;
    timer_def->timerid  = timerid;
    timer_def->argument = argument;
    return (osTimerId)timer_def;
}

osTimerId_t osTimerNew(osTimerFunc_t func, osTimerType_t type, void *argument, const osTimerAttr_t *attr)
{
    osTimerDef_t *timerdef = (osTimerDef_t *)zalloc(sizeof(osTimerDef_t));
    timerdef->ptimer = func;
    memcpy(&timerdef->attr,attr,sizeof(osTimerAttr_t));
    return osTimerCreate(timerdef,type,argument);
}

osStatus osTimerStart (osTimerId timer_id, uint32_t millisec)
{
    struct itimerspec value;
    int ret;
    osTimerDef_t *timer_def = (osTimerDef_t *)timer_id;
    if (timer_def == NULL || timer_def->timerid == NULL)
    {
        swarn("timerid is Null\n");
        return osErrorParameter;
    }
    value.it_value.tv_sec     = millisec/1000;
    value.it_value.tv_nsec    = (millisec%1000)*1000*1000;
    if (timer_def->type == osTimerPeriodic)
    {
        value.it_interval.tv_sec     = millisec/1000;
        value.it_interval.tv_nsec    = (millisec%1000)*1000*1000;
    }
    else
    {
        value.it_interval.tv_sec  = 0;
        value.it_interval.tv_nsec = 0;
    }
    ret = timer_settime(*(timer_t *)(timer_def->timerid), CLOCK_REALTIME, &value, NULL);
    sinfo("osTimerStart ret=%d,timerid=0x%x,millisec=%d\n",ret,*(unsigned int *)(timer_def->timerid),(unsigned int)millisec);
    return ret;
}


osStatus osTimerStop (osTimerId timer_id)
{
    struct itimerspec value;
    int ret;
    osTimerDef_t *timer_def = (osTimerDef_t *)timer_id;
    if (timer_def == NULL || timer_def->timerid == NULL)
    {
        swarn("timerid is Null\n");
        return osErrorParameter;
    }
    value.it_value.tv_sec     = 0;
    value.it_value.tv_nsec    = 0;
    value.it_interval.tv_sec  = 0;
    value.it_interval.tv_nsec = 0;
    ret = timer_settime(*(timer_t *)(timer_def->timerid),CLOCK_REALTIME,&value,NULL);
    //ret = timer_delete(timer_def->timerid);
    sinfo("osTimerStop ret=%d,timerid=0x%x\n",ret,*(unsigned int *)(timer_def->timerid));
    return ret;
}

/// Check if a timer is running.
uint32_t osTimerIsRunning (osTimerId_t timer_id)
{
  struct itimerspec value;
  osTimerDef_t *timer_def = (osTimerDef_t *)timer_id;
  int ret = timer_gettime(*(timer_t *)(timer_def->timerid),&value);
  sinfo("osTimerIsRunning ret=%d,timerid=0x%x,value.it_value=%d\n",ret,*(unsigned int *)(timer_def->timerid),value.it_value.tv_nsec);
  if (ret != 0 || (value.it_value.tv_sec ==0 && value.it_value.tv_nsec ==0))
    return 0;
  return 1;
}

osStatus osTimerDelete (osTimerId timer_id)
{
    osTimerDef_t *timer_def = (osTimerDef_t *)timer_id;
    if (timer_def == NULL || timer_def->timerid == NULL)
    {
        swarn("timerid is Null\n");
        return osErrorParameter;
    }
    int ret = timer_delete(*(timer_t *)(timer_def->timerid));
    sinfo("osTimerDelete ret=%d,timerid=0x%x\n",ret,*(unsigned int *)(timer_def->timerid));
    free(timer_def->timerid);
    timer_def->timerid = NULL;
    return ret;
}

int32_t osSignalSet (osThreadId thread_id, int32_t signals)
{
    int ret = OK;
    if (signals & (0xFFFFFFFF << osFeature_Signals))
        return 0x80000000;
    if (thread_id == NULL)
    {
        swarn("thread_id is Null\n");
        return osErrorParameter;
    }
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    pthread_mutex_t * mutex = (pthread_mutex_t *)(thread_def->mutex);
    pthread_cond_t * cond = (pthread_cond_t *)(thread_def->cond);
    sinfo("thread_id=0x%x,signals=%ld,events=0x%x,waits=0x%x,sem_count=%d\n",(unsigned int)thread_id,signals,thread_def->events,thread_def->waits,cond->sem.semcount);
    if (!in_isr())
        pthread_mutex_lock(mutex);
    uint32_t sig = thread_def->events;
    thread_def->events |= (uint16_t)signals;
    if (thread_def->waits != 0xffff)
    {
        if ((thread_def->events & thread_def->waits) == thread_def->waits) {
            if (cond->sem.semcount <= 0)
                ret = sem_post(&cond->sem);
        }
    }
    else
    {
        if (cond->sem.semcount <= 0)
            ret = sem_post(&cond->sem);
    }
    if (!in_isr())
        pthread_mutex_unlock(mutex);

    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return sig;
}

int32_t osSignalClear (osThreadId thread_id, int32_t signals)
{
    if (signals & (0xFFFFFFFF << osFeature_Signals))
        return 0x80000000;
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    pthread_mutex_t * mutex = (pthread_mutex_t *)(thread_def->mutex);
    pthread_cond_t * cond = (pthread_cond_t *)(thread_def->cond);
    sinfo("thread_id=0x%x,signals=%ld,events=0x%x,waits=0x%x,sem_count=%d\n",(unsigned int)thread_id,signals,thread_def->events,thread_def->waits,cond->sem.semcount);
    pthread_mutex_lock(mutex);
    uint32_t sig = thread_def->events;
    thread_def->events &= ~(uint16_t)signals;
    if (cond->sem.semcount > 0)
        sem_wait(&cond->sem);
    pthread_mutex_unlock(mutex);
    return sig;
}

int32_t osSignalGet (osThreadId thread_id)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    return thread_def->events;
}

osEvent osSignalWait (int32_t signals, uint32_t millisec)
{
    int ret;
    osEvent retEvt = {0,};
#if !USE_PTHREAD_PORTING
#if (WIFI_STACK_VER == 2)
    if (rwnx_task_idx[0]) {
        while(rwnx_task_idx[1] == 0) {
            osDelay(1);
        }
        rwnx_task_idx[0] = 0;
    }

    if (rwnx_task_idx[2]) {
        while(rwnx_task_idx[3] == 0) {
            osDelay(1);
        }
        rwnx_task_idx[2] = 0;
    }
#endif /* (WIFI_STACK_VER == 2) */
#endif
    osThreadDef_t *thread_def = (osThreadDef_t *)osThreadGetId();
    sinfo("thread_def=%x,signals=%ld\n",(unsigned int)thread_def,signals);
    if (thread_def == NULL)
    {
        retEvt.status = osErrorValue;
        return retEvt;
    }
#ifndef __ARM_ARCH_ISA_ARM
    if (in_isr() || sched_idletask())
    {
        _err("osSignalWait  on ISR Or Idle, ERROR PLEASE CHECK!!!!!\n");
        print_backtrace();
        retEvt.status = osErrorISR;
        return retEvt;
    }
#endif
    pthread_mutex_t * mutex = (pthread_mutex_t *)(thread_def->mutex);
    pthread_cond_t * cond = (pthread_cond_t *)(thread_def->cond);
    sinfo("thread_id=0x%x,signals=%ld,events=0x%x,waits=0x%x,sem_count=%d\n",(unsigned int)thread_def,signals,thread_def->events,thread_def->waits,cond->sem.semcount);
    pthread_mutex_lock(mutex);
    uint32_t lk = int_lock();

    U16 wait_flags = signals;
    if (signals != 0) {
      /* Check for AND-connected events */
      if ((thread_def->events & wait_flags) == wait_flags) {
        thread_def->events &= ~wait_flags;
        retEvt.status = osEventSignal;
        retEvt.value.signals = signals;
        int_unlock(lk);
        if (cond->sem.semcount > 0)
            sem_wait(&cond->sem);
        pthread_mutex_unlock(mutex);
        return retEvt;
      }
    }
    else {
      wait_flags = 0xffff;
      /* Check for OR-connected events */
      if (thread_def->events & wait_flags) {
        thread_def->waits = 0;
        retEvt.value.signals = thread_def->events & wait_flags;
        thread_def->events &= ~wait_flags;
        retEvt.status = osEventSignal;
        int_unlock(lk);
        if (cond->sem.semcount > 0)
            sem_wait(&cond->sem);
        pthread_mutex_unlock(mutex);
        return retEvt;
      }
    }
    /* Task has to wait */
    thread_def->waits = wait_flags;
    int_unlock(lk);
    if (millisec != osWaitForever)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        ret = pthread_cond_timedwait(cond, mutex, &ts);
    }
    else
    {
        ret = pthread_cond_wait(cond, mutex);
    }
    lk = int_lock();
    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    if (ret == OK) {
      retEvt.status = osEventSignal;
        if (wait_flags == 0xffff) {
            retEvt.value.signals = thread_def->events;
            thread_def->events = 0;
            thread_def->waits = 0;
        }
        else {
            retEvt.value.signals = signals;
            thread_def->events &= ~wait_flags;
        }
    } else if (ret == ETIMEDOUT){
      retEvt.status = millisec ? osEventTimeout : osOK;
      retEvt.value.signals = 0;
    }

    sinfo("thread_id=0x%x,signals=%ld,v=0x%x,status=0x%x,signals=%d\n",(unsigned int)thread_def,signals,retEvt.value.v,retEvt.status,retEvt.value.signals);
    thread_def->waits = 0;
    int_unlock(lk);
    pthread_mutex_unlock(mutex);
    return retEvt;
}

uint32_t osThreadFlagsSet (osThreadId_t thread_id, uint32_t flags)
{
    return (uint32_t)osSignalSet(thread_id, flags);
}

uint32_t osThreadFlagsClear (uint32_t flags)
{
    return (uint32_t)osSignalClear(osThreadGetId(), flags);
}

uint32_t osThreadFlagsWait (uint32_t flags, uint32_t options, uint32_t timeout)
{
    osEvent ret = osSignalWait(flags,timeout);
    return ret.status;
}

typedef struct {
    osThreadId_t thread_id;
    osEventFlagsAttr_t attr;
}osEvent_t;

#define evtinfo _warn
osEventFlagsId_t osEventFlagsNew (const osEventFlagsAttr_t *attr)
{
    osEvent_t *evt = (osEvent_t *)zalloc(sizeof(osEvent_t));
    if (evt != NULL)
    {
        evt->thread_id = osThreadGetId();
        if (attr != NULL)
            memcpy(&evt->attr,attr,sizeof(osEventFlagsAttr_t));
        evtinfo("evt=0x%x,thread_id=0x%x\n",(unsigned int)evt,(unsigned int)evt->thread_id);
    }
    return evt;
}

/// Get name of an Event Flags object.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \return name as null-terminated string.
const char *osEventFlagsGetName (osEventFlagsId_t ef_id)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    return evt->attr.name;
}

/// Set the specified Event Flags.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \param[in]     flags         specifies the flags that shall be set.
/// \return event flags after setting or error code if highest bit set.
uint32_t osEventFlagsSet (osEventFlagsId_t ef_id, uint32_t flags)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    int32_t ret = osSignalSet(evt->thread_id, flags);
    int32_t evet = osSignalGet(evt->thread_id);
    evtinfo("evt=0x%x,thread_id=0x%x,ret=0x%x,evet=0x%x\n",(unsigned int)evt,(unsigned int)evt->thread_id,ret,evet);
    if (ret == OK)
        return evet;
    return ret;
}

/// Clear the specified Event Flags.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \param[in]     flags         specifies the flags that shall be cleared.
/// \return event flags before clearing or error code if highest bit set.
uint32_t osEventFlagsClear (osEventFlagsId_t ef_id, uint32_t flags)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    int32_t evet = osSignalGet(evt->thread_id);
    int32_t ret = osSignalClear(evt->thread_id, flags);
    evtinfo("evt=0x%x,thread_id=0x%x,ret=0x%x,evet=0x%x\n",(unsigned int)evt,(unsigned int)evt->thread_id,ret,evet);
    return evet;
}

/// Get the current Event Flags.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \return current event flags.
uint32_t osEventFlagsGet (osEventFlagsId_t ef_id)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    return osSignalGet(evt->thread_id);
}

/// Wait for one or more Event Flags to become signaled.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \param[in]     flags         specifies the flags to wait for.
/// \param[in]     options       specifies flags options (osFlagsXxxx).
/// \param[in]     timeout       \ref CMSIS_RTOS_TimeOutValue or 0 in case of no time-out.
/// \return event flags before clearing or error code if highest bit set.
uint32_t osEventFlagsWait (osEventFlagsId_t ef_id, uint32_t flags, uint32_t options, uint32_t timeout)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    osThreadId_t thread_id = osThreadGetId();
    if (thread_id != evt->thread_id)
    {
        _err("osEvent thread_id may not right, init thread:%d, wait thread:%d\n",evt->thread_id->thread, thread_id->thread);
    }
    if (timeout == 0)
        timeout = osWaitForever;
    osEvent ret = osSignalWait(flags,timeout);
    evtinfo("evt=0x%x,thread_id=0x%x,flags=0x%x,evet=0x%x\n",(unsigned int)evt,(unsigned int)evt->thread_id,flags,ret.value.signals);
    return ret.value.signals;
}

/// Delete an Event Flags object.
/// \param[in]     ef_id         event flags ID obtained by \ref osEventFlagsNew.
/// \return status code that indicates the execution status of the function.
osStatus_t osEventFlagsDelete (osEventFlagsId_t ef_id)
{
    osEvent_t *evt = (osEvent_t *)ef_id;
    ASSERT(evt != NULL, "error ef_id is null\n");
    osThreadId_t thread_id = osThreadGetId();
    if (thread_id != evt->thread_id)
    {
        _err("osEvent thread_id may not right, init thread:%d, wait thread:%d\n",evt->thread_id->thread, thread_id->thread);
    }
    uint32_t flags = osEventFlagsGet(ef_id);
    uint32_t ret = osEventFlagsClear(ef_id,flags);
    evtinfo("evt=0x%x,thread_id=0x%x,flags=0x%x,ret=0x%x\n",(unsigned int)evt,(unsigned int)evt->thread_id,flags,ret);
    free(ef_id);
    return OK;
}

osMutexId osMutexCreate (osMutexDef_t *mutex_def)
{
    pthread_mutexattr_t attr = {0};
#ifdef CONFIG_PTHREAD_MUTEX_TYPES
    attr.type = PTHREAD_MUTEX_RECURSIVE;
#endif
    mutex_def->mutex = zalloc(sizeof(pthread_mutex_t));
    int ret = pthread_mutex_init((pthread_mutex_t *)(mutex_def->mutex),&attr);
    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return (osMutexId)mutex_def;
}

osStatus osMutexWait (osMutexId mutex_id, uint32_t millisec)
{
    int ret = OK;
    osMutexDef_t *mutex_def = (osMutexDef_t *)mutex_id;
    if (in_isr() || sched_idletask())
    {
        _err("Mutex wait on ISR Or Idle, ERROR PLEASE CHECK!!!!!\n");
        print_backtrace();
        return osErrorISR;
    }
    if (mutex_def == NULL) return osErrorParameter;
    if (osWaitForever != millisec)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        ret = pthread_mutex_timedlock((pthread_mutex_t *)(mutex_def->mutex),&ts);
    }
    else
        ret = pthread_mutex_lock((pthread_mutex_t *)(mutex_def->mutex));

    if (ret != OK && ret != ETIMEDOUT)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);

    return ret;
}

osStatus osMutexRelease (osMutexId mutex_id)
{
    osMutexDef_t *mutex_def = (osMutexDef_t *)mutex_id;
    if (mutex_def == NULL) return osErrorParameter;
    int ret = pthread_mutex_unlock((pthread_mutex_t *)(mutex_def->mutex));
    if (ret != OK)
    {
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
        return osErrorResource;
    }
    return ret;
}


osStatus osMutexDelete (osMutexId mutex_id)
{
    osMutexDef_t *mutex_def = (osMutexDef_t *)mutex_id;
    if (mutex_def == NULL) return osErrorParameter;
    int ret = pthread_mutex_destroy((pthread_mutex_t *)(mutex_def->mutex));
    free(mutex_def->mutex);
    mutex_def->mutex = NULL;
    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return ret;
}

osSemaphoreId osSemaphoreCreate (osSemaphoreDef_t *semaphore_def, int32_t count)
{
    semaphore_def->semaphore = zalloc(sizeof(sem_t));
    int ret = sem_init((sem_t *)(semaphore_def->semaphore),0,count);

    sinfo("create sem:0x%x, count:%d\n", (unsigned int)semaphore_def, ((sem_t *)(semaphore_def->semaphore))->semcount);
    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return (osSemaphoreId)semaphore_def;
}

int32_t osSemaphoreWait (osSemaphoreId semaphore_id, uint32_t millisec)
{
    osSemaphoreDef_t *semaphore_def = (osSemaphoreDef_t *)semaphore_id;
    if (semaphore_def == NULL) return osErrorParameter;
    if (in_isr() || sched_idletask())
    {
        _err("Sem wait on ISR OR IDLE, ERROR PLEASE CHECK!!!!!\n");
        print_backtrace();
        return osErrorISR;
    }
    int ret, stat;

    sinfo("semaphore_id=%p,millisec=%ld\n",semaphore_id,millisec);
    if (osWaitForever != millisec)
    {

        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        stat = sem_timedwait((sem_t *)(semaphore_def->semaphore), &ts);
    }
    else
        stat = sem_wait((sem_t *)(semaphore_def->semaphore));

    switch (stat)
    {
      case OK:
          ret = (int32_t)(((sem_t *)(semaphore_def->semaphore))->semcount) + 1;
          break;
      default:
          if( errno==ETIMEDOUT )
          {
              ret = 0;
          }
          else
          {
              ret = -1;
              _err("ret=%d errno=%d,id=%p, ERROR PLEASE CHECK!!!!!\n", stat, errno, semaphore_id);
              print_backtrace();
          }
          break;
    }

    return ret;
}

uint32_t osSemaphoreGetCount (osSemaphoreId semaphore_id)
{
    osSemaphoreDef_t *semaphore_def = (osSemaphoreDef_t *)semaphore_id;

    if (semaphore_def == NULL)
        return osErrorParameter;

    sinfo("get sem:0x%x, count:%d", (unsigned int)semaphore_def, ((sem_t *)(semaphore_def->semaphore))->semcount);
    //print_backtrace();
#if 1
    if (((sem_t *)(semaphore_def->semaphore))->semcount < 0)
        return 0;
    return ((sem_t *)(semaphore_def->semaphore))->semcount;
#else
    return 0;
#endif
}

osStatus osSemaphoreRelease (osSemaphoreId semaphore_id)
{
    osSemaphoreDef_t *semaphore_def = (osSemaphoreDef_t *)semaphore_id;
    if (semaphore_def == NULL)
    {
        return osErrorParameter;
    }

    int ret = sem_post((sem_t *)(semaphore_def->semaphore));

    if (ret != OK)
    {
        _err("ret=%d err=%d, ERROR PLEASE CHECK!!!!!\n",ret, get_errno());
        print_backtrace();
    }

    return ret;
}

osStatus osSemaphoreDelete (osSemaphoreId semaphore_id)
{
    osSemaphoreDef_t *semaphore_def = (osSemaphoreDef_t *)semaphore_id;
    if (semaphore_def == NULL) return osErrorParameter;
    int ret = sem_destroy((sem_t *)(semaphore_def->semaphore));
    free(semaphore_def->semaphore);
    semaphore_def->semaphore = NULL;
    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return ret;
}


osPoolId osPoolCreate (osPoolDef_t *pool_def)
{
    uint32_t item_alain_size = 1<<(fls(pool_def->item_sz)+1);
    pool_def->pool = zalloc(item_alain_size*pool_def->pool_sz);
    GRAN_HANDLE  ret = gran_initialize(pool_def->pool, pool_def->pool_sz*item_alain_size,
                                fls(pool_def->item_sz)+1, 0);
    pool_def->handle = ret;
    return pool_def;
}

osStatus osPoolDelete(osPoolId pool_id)
{
    osPoolDef_t *pool_def = (osPoolDef_t *)pool_id;
    gran_release((GRAN_HANDLE)(pool_def->handle));
    free(pool_def->pool);
    return osOK;
}

void *osPoolAlloc (osPoolId pool_id)
{
    osPoolDef_t *pool_def = (osPoolDef_t *)pool_id;
    return gran_alloc((GRAN_HANDLE)(pool_def->handle),pool_def->item_sz);
}

void *osPoolCAlloc (osPoolId pool_id)
{
    osPoolDef_t *pool_def = (osPoolDef_t *)pool_id;
    void *ret =  gran_alloc((GRAN_HANDLE)(pool_def->handle),pool_def->item_sz);
    memset(ret,0,pool_def->item_sz);
    return ret;
}

osStatus osPoolFree (osPoolId pool_id, void *block)
{
    osPoolDef_t *pool_def = (osPoolDef_t *)pool_id;
    gran_free((GRAN_HANDLE)(pool_def->handle),block,pool_def->item_sz);
    return osOK;
}

// Message Queue Management Public API

/// Create and Initialize Message Queue
osMessageQId osMessageCreate (const osMessageQDef_t *queue_def, osThreadId thread_id) {
    struct mq_attr attr;
    struct file *mqfile;
    int ret;

    if ((queue_def == NULL) ||
        (queue_def->queue_sz == 0)) {
      return (osMessageQId)NULL;
    }
    attr.mq_maxmsg  = queue_def->queue_sz;
    attr.mq_msgsize = sizeof(void*);
    attr.mq_curmsgs = 0;
    attr.mq_flags   = 0;

    mqfile = zalloc(sizeof(struct file));
    if (!mqfile)
        return (osMessageQId)NULL;

    ret = file_mq_open(mqfile,queue_def->name, O_RDWR | O_CREAT, 0644, &attr);
    if (ret < 0) {
        free(mqfile);
        _err("ERROR open %s failed, ret=0x%x \n",queue_def->name,ret);
        return (osMessageQId)NULL;
    }

    return (osMessageQId)mqfile;
}

/// Put a Message to a Queue
osStatus osMessagePut (osMessageQId queue_id, uint32_t info, uint32_t millisec) {
#define MESSAGE_PRIORITY (SCHED_PRIORITY_DEFAULT)

    int ret;
    osStatus status = osOK;

    if (queue_id == (osMessageQId)NULL) {
        return osErrorParameter;
    }
    if (0 != millisec)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        ret = file_mq_timedsend((struct file *)queue_id, (FAR const char *) &info, sizeof(info), MESSAGE_PRIORITY, &ts);
    }
    else
    {
        ret = file_mq_send((struct file *)queue_id, (FAR const char *) &info, sizeof(info), MESSAGE_PRIORITY);
    }

    if (ret != OK) {
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
        status = osErrorOS;
    }
    return status;
}

/// Get a Message or Wait for a Message from a Queue
os_InRegs osEvent osMessageGet (osMessageQId queue_id, uint32_t millisec) {
    osEvent event = {0,};
    int ret;

    if (queue_id == (osMessageQId)NULL) {
      event.status = osErrorParameter;
      return event;
    }
    if (osWaitForever != millisec)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        ret = file_mq_timedreceive((struct file *)queue_id, (FAR char *) &event.value.v, sizeof(void*), NULL,&ts);
    }
    else
        ret = file_mq_receive((struct file *)queue_id, (FAR char *) &event.value.v, sizeof(void*), NULL);

    event.status = osEventMessage;
    if (ret != sizeof(void*))
    {
        if (ret == -ETIMEDOUT)
        {
            event.status = osEventTimeout;
        }
        else
        {
            _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
            event.status = osErrorResource;
        }
    }

    return event;
}

osMailQId osMailCreate (osMailQDef_t *queue_def, osThreadId thread_id)
{
    struct mq_attr attr;
    attr.mq_maxmsg = queue_def->queue_sz;
    attr.mq_msgsize = 4;
    struct file *mqfile = zalloc(sizeof(struct file));
    if (!mqfile)
        return NULL;

    if (file_mq_open(mqfile,queue_def->name,O_RDWR |O_CREAT,0,&attr)<0)
    {
        _err("error queue_def->name=%s\n",queue_def->name);
        free(mqfile);
        return NULL;
    }

    queue_def->mq = mqfile;
    uint32_t item_alain_size = 1<<(fls(queue_def->item_sz)+1);
    queue_def->pool = zalloc(item_alain_size*queue_def->queue_sz);
    queue_def->mq_p = gran_initialize(queue_def->pool, queue_def->queue_sz * item_alain_size,
                                fls(queue_def->item_sz)+1, 0);

    swarn("osMailCreate mqid=0x%x queue_def->mq_p=0x%x\n",queue_def->mq,(unsigned int)queue_def->mq_p);
    return queue_def;
}

void *osMailAlloc (osMailQId queue_id, uint32_t millisec)
{
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    return gran_alloc((GRAN_HANDLE)(queue_def->mq_p),queue_def->item_sz);
}

void *osMailCAlloc (osMailQId queue_id, uint32_t millisec)
{
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    void *ret =  gran_alloc((GRAN_HANDLE)(queue_def->mq_p),queue_def->item_sz);
    memset(ret,0,queue_def->item_sz);
    return ret;
}

osStatus osMailPut (osMailQId queue_id, void *mail)
{
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    sinfo("queue_def=0x%x id=0x%x,mail=0x%x\n",(unsigned int)queue_def,queue_def->mq,(unsigned int)mail);

    int ret = file_mq_send((struct file *)(queue_def->mq),(FAR const char *)&mail,4,0);

    if (ret != OK)
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
    return ret;
}

osEvent osMailGet (osMailQId queue_id, uint32_t millisec)
{
    osEvent retEvt = {0,};
    int ret;
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    if (millisec != osWaitForever)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = millisec/1000;
        ts2.tv_nsec = (millisec%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),millisec=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, millisec);
        ret = file_mq_timedreceive((struct file *)(queue_def->mq),(FAR char *)&retEvt.value.p,sizeof(void*),NULL,&ts);
    }
    else
        ret = file_mq_receive((struct file *)(queue_def->mq),(FAR char *)&retEvt.value.p,sizeof(void*),NULL);

    if (ret < 0 && ret != -ETIMEDOUT)
        {_err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);print_backtrace();}
    if (ret == sizeof(void*))
    {
        if (retEvt.value.p == NULL)
            retEvt.status = osErrorResource;
        else
            retEvt.status = osEventMail;
    }
    else
    {
        if (ret == -ETIMEDOUT)
            retEvt.status = osEventTimeout;
        else
            retEvt.status = osErrorResource;
    }
    return retEvt;
}

uint32_t osMailGetCount (osMailQId queue_id)
{
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    struct mq_attr mq_stat;
    if (file_mq_getattr((struct file *)(queue_def->mq),&mq_stat) < 0)
        return 0;
    return mq_stat.mq_curmsgs;
}

osStatus osMailFree (osMailQId queue_id, void *mail)
{
    osMailQDef_t *queue_def = (osMailQDef_t *)queue_id;
    gran_free((GRAN_HANDLE)(queue_def->mq_p),mail,queue_def->item_sz);
    return osOK;
}

osThreadId osMutexGetOwner (osMutexId mutex_id)
{
    osMutexDef_t *mutex_def = (osMutexDef_t *)mutex_id;
#if defined(CONFIG_VERSION) && (CONFIG_VERSION != 0)
    return (osThreadId)nxmutex_get_holder(&(((pthread_mutex_t *)(mutex_def->mutex))->mutex));
#else
    return (osThreadId)((pthread_mutex_t *)(mutex_def->mutex))->pid;
#endif
}

extern void nuttx_showtask_id(pid_t pid);
osStatus osThreadShow (osThreadId thread_id)
{
#ifdef CONFIG_BOARD_CRASHDUMP
    osThreadDef_t *thread_def = (osThreadDef_t *)thread_id;
    nuttx_showtask_id(thread_def->thread);
#endif
    return osOK;
}

int task_idle_health_check(void)
{
#ifdef CONFIG_SCHED_CPULOAD
    struct cpuload_s load;
    clock_cpuload(0, &load);
    _err("--- Task idle  active:%ld, total:%ld\n", load.active , load.total);
#endif
    return osOK;
}

uint32_t osThreadGetStackSpace (osThreadId thread_id)
{
  uint32_t size = 0;
  //TODO
  return size;
}

__attribute__((weak)) void bt_drv_reg_op_ble_scan_gain(uint8_t gain)
{

}

__attribute__((weak)) void bt_drv_reg_op_ble_adv_gain(uint8_t gain)
{
}

__attribute__((weak)) void bt_drv_reg_op_ble_wait_sync_gain(uint8_t gain)
{
}

void hal_trace_init_program_regions(void)
{
#ifdef CONFIG_UNWINDER_STACK_POINTER
// Avoid reading out of valid memory region when parsing instruction content
#define X_ADDR_OFFSET                   0x10

  static void *g_program_regions[] =
  {
    RAMX_BASE + X_ADDR_OFFSET, RAMX_BASE + RAMX_SIZE,
#if defined(PSRAMX_BASE) && (PSRAM_SIZE != 0)
    PSRAMX_BASE + X_ADDR_OFFSET, PSRAMX_BASE + PSRAM_SIZE,
#endif
#if defined(PSRAMUHSX_BASE) && (PSRAMUHS_SIZE != 0)
    PSRAMUHSX_BASE + X_ADDR_OFFSET, PSRAMUHSX_BASE + PSRAMUHS_SIZE,
#endif
#ifdef RAMXRET_BASE
    RAMXRET_BASE + X_ADDR_OFFSET, RAMXRET_BASE + RAMRET_SIZE,
#endif

    // Check flash location
#ifndef NO_FLASH_BASE_ACCESS
    FLASHX_BASE + X_ADDR_OFFSET, FLASHX_BASE + FLASH_SIZE,
#endif

#if defined (__ARM_FEATURE_CMSE) && (__ARM_FEATURE_CMSE == 3U)
    RAMX_NS_BASE + X_ADDR_OFFSET, RAMX_NS_BASE + RAM_NS_SIZE,
    FLASHX_BASE + NS_APP_START_OFFSET + X_ADDR_OFFSET, FLASHX_BASE + FLASH_SIZE,
#endif

    //#define CHECK_ROM_CODE
#ifdef CHECK_ROM_CODE
#ifdef ROM_EXT_SIZE
#define ROM_TOTAL_SIZE                      (ROM_SIZE + ROM_EXT_SIZE)
#else
#define ROM_TOTAL_SIZE                      (ROM_SIZE)
#endif
    ROMX_BASE + (NVIC_USER_IRQ_OFFSET * 4), ROMX_BASE + ROM_TOTAL_SIZE,
#endif
    NULL, NULL
  };

  up_backtrace_init_code_regions(g_program_regions);
#endif
}

#if 0//defined(CONFIG_ARCH_CHIP_DEBUG_H)
#include <nuttx/init.h>
#include <nuttx/arch.h>
#include <nuttx/init.h>
#include <nuttx/arch.h>
#include <nuttx/clock.h>
#include <nuttx/streams.h>
#include "syslog.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

#if defined(CONFIG_SYSLOG_PRIORITY)
static FAR const char * g_priority_str[] =
  {
    "EMERG", "ALERT", "CRIT", "ERROR",
    "WARN", "NOTICE", "INFO", "DEBUG"
  };
#endif

int hal_trace_print_time(uint32_t seq, enum TR_LEVEL_T level, enum TR_MODULE_T module, char *buf, unsigned int size)
{
  struct lib_memoutstream_s stream;
  int priority = level;
  int ret = 0;
#if CONFIG_TASK_NAME_SIZE > 0 && defined(CONFIG_SYSLOG_PROCESS_NAME)
  struct tcb_s *tcb;
#endif
#ifdef CONFIG_SYSLOG_TIMESTAMP
  struct timespec ts;
#if defined(CONFIG_SYSLOG_TIMESTAMP_FORMATTED)
  struct tm tm;
  char date_buf[CONFIG_SYSLOG_TIMESTAMP_BUFFER];
#endif
#endif

  /* Wrap the low-level output in a stream object and let lib_vsprintf
   * do the work.
   */

  lib_memoutstream(&stream,buf,size);


  if (priority >= LOG_EMERG)
    {
#ifdef CONFIG_SYSLOG_TIMESTAMP
      ts.tv_sec = 0;
      ts.tv_nsec = 0;

#if defined(CONFIG_SYSLOG_TIMESTAMP_FORMATTED)
      memset(&tm, 0, sizeof(tm));
#endif

      /* Get the current time.  Since debug output may be generated very early
       * in the start-up sequence, hardware timer support may not yet be
       * available.
       */

      if (OSINIT_HW_READY())
        {
#if defined(CONFIG_SYSLOG_TIMESTAMP_REALTIME)
          /* Use CLOCK_REALTIME if so configured */

          clock_gettime(CLOCK_REALTIME, &ts);

#else
          /* Prefer monotonic when enabled, as it can be synchronized to
           * RTC with clock_resynchronize.
           */

          clock_gettime(CLOCK_MONOTONIC, &ts);
#endif

          /* Prepend the message with the current time, if available */

#if defined(CONFIG_SYSLOG_TIMESTAMP_FORMATTED)
#if defined(CONFIG_SYSLOG_TIMESTAMP_LOCALTIME)
          localtime_r(&ts.tv_sec, &tm);
#else
          gmtime_r(&ts.tv_sec, &tm);
#endif
#endif
        }

#if defined(CONFIG_SYSLOG_TIMESTAMP_FORMATTED)
      ret = strftime(date_buf, CONFIG_SYSLOG_TIMESTAMP_BUFFER,
                     CONFIG_SYSLOG_TIMESTAMP_FORMAT, &tm);

      if (ret > 0)
        {
#if defined(CONFIG_SYSLOG_TIMESTAMP_FORMAT_MICROSECOND)
          ret = lib_sprintf(&stream.public, "[%s.%06ld] ",
                            date_buf, ts.tv_nsec / NSEC_PER_USEC);
#else
          ret = lib_sprintf(&stream.public, "[%s] ", date_buf);
#endif
        }
#else
      ret = lib_sprintf(&stream.public, "[%5jd.%06ld] ",
                        (uintmax_t)ts.tv_sec, ts.tv_nsec / NSEC_PER_USEC);
#endif
#endif

#if defined(CONFIG_SMP)
      ret += lib_sprintf(&stream.public, "[CPU%d] ", up_cpu_index());
#endif

#if defined(CONFIG_SYSLOG_PROCESSID)
      /* Prepend the Process ID */

      ret += lib_sprintf(&stream.public, "[%2d] ", (int)gettid());
#endif
    }

#if defined(CONFIG_SYSLOG_COLOR_OUTPUT)
  /* Set the terminal style according to message priority. */

  switch (priority)
    {
      case LOG_EMERG:   /* Red, Bold, Blinking */
        ret += lib_sprintf(&stream.public, "\e[31;1;5m");
        break;

      case LOG_ALERT:   /* Red, Bold */
        ret += lib_sprintf(&stream.public, "\e[31;1m");
        break;

      case LOG_CRIT:    /* Red, Bold */
        ret += lib_sprintf(&stream.public, "\e[31;1m");
        break;

      case LOG_ERR:     /* Red */
        ret += lib_sprintf(&stream.public, "\e[31m");
        break;

      case LOG_WARNING: /* Yellow */
        ret += lib_sprintf(&stream.public, "\e[33m");
        break;

      case LOG_NOTICE:  /* Bold */
        ret += lib_sprintf(&stream.public, "\e[1m");
        break;

      case LOG_INFO:    /* Normal */
        break;

      case LOG_DEBUG:   /* Dim */
        ret += lib_sprintf(&stream.public, "\e[2m");
        break;
    }
#endif

#if defined(CONFIG_SYSLOG_PRIORITY)
  /* Prepend the message priority. */

  ret += lib_sprintf(&stream.public, "[%6s] ", g_priority_str[priority]);
#endif

#if defined(CONFIG_SYSLOG_PREFIX)
  /* Prepend the prefix, if available */

  ret += lib_sprintf(&stream.public, "[%s] ", CONFIG_SYSLOG_PREFIX_STRING);
#endif

#if CONFIG_TASK_NAME_SIZE > 0 && defined(CONFIG_SYSLOG_PROCESS_NAME)
  /* Prepend the process name */

  tcb = nxsched_get_tcb(gettid());
  ret += lib_sprintf(&stream.public, "%s: ",
                     (tcb != NULL) ? tcb->name : "(null)");
#endif

  /* Generate the output */

  //ret += lib_vsprintf(&stream.public, fmt, *ap);

#if defined(CONFIG_SYSLOG_COLOR_OUTPUT)
  /* Reset the terminal style back to normal. */

  ret += lib_sprintf(&stream.public, "\e[0m");
#endif

  return ret;
}
#endif

#if !defined(CONFIG_ARCH_CHIP_DEBUG_H)
#include <nuttx/init.h>

BOOT_TEXT_SRAM_LOC int hal_trace_printf(uint32_t attr, const char *fmt, ...)
{
    va_list ap;
    char buf[256];
    int len = 0;

    va_start(ap, fmt);
    extern int hal_trace_format_va(uint32_t attr, char *buf, unsigned int size, const char *fmt, va_list ap);
    extern int hal_trace_print_time(uint32_t seq, enum TR_LEVEL_T level, enum TR_MODULE_T module, char *buf, unsigned int size);
#if defined(CONFIG_SMP) && !defined(CHIP_A7_DSP)
    if (in_int_locked() || !OSINIT_HW_READY())
#else
    if (!OSINIT_HW_READY())
#endif
    {
        enum TR_LEVEL_T level;
        enum TR_MODULE_T module;
        bool is_nolf = ((attr & TR_ATTR_NO_LF) != 0);
        level = GET_BITFIELD(attr, TR_ATTR_LEVEL);
        module = GET_BITFIELD(attr, TR_ATTR_MOD);

        if ((attr & TR_ATTR_NO_TS) == 0) {
            len += hal_trace_print_time(0, level, module, &buf[len], sizeof(buf) - len);
        }
        len += hal_trace_format_va(attr, &buf[len], sizeof(buf) - len, fmt, ap);
        hal_trace_output((unsigned char *)buf, len);
    }
    else
    {
        len = snprintf(buf, 256,"%s\n", fmt);
        if (len >= 255)
        {
            buf[254] = '\n';
            buf[255] = 0;
        }
        fmt = buf;
        vsyslog(GET_BITFIELD(attr, TR_ATTR_LEVEL)+1, fmt , ap);
    }

    va_end(ap);
    return len;
}
#endif

void NVIC_SetIrqPriority(uint16_t irq)
{
    NVIC_SetPriority(irq,IRQ_PRIORITY_NORMAL);
}

osThreadId_t osThreadNew (osThreadFunc_t func, void *argument, const osThreadAttr_t *attr)
{
    osThreadDef_t *thread_def = (osThreadDef_t *)zalloc(sizeof(osThreadDef_t));
    thread_def->priority = attr ? attr->priority : osPriorityNormal;
    thread_def->start_routine = func;
    thread_def->stacksize = attr ? attr->stack_size : 4096;
    thread_def->name = attr ? attr->name: "cmsis_thread";
    return osThreadCreate(thread_def,argument);
}

osSemaphoreId_t osSemaphoreNew (uint32_t max_count, uint32_t initial_count, const osSemaphoreAttr_t *attr)
{
    osSemaphoreDef_t *semaphore_def;

    attr = attr;
    semaphore_def = malloc(sizeof(osSemaphoreDef_t));
    if (semaphore_def == NULL)
        return (osSemaphoreId_t)NULL;

    return osSemaphoreCreate(semaphore_def, initial_count);
}

osStatus_t osSemaphoreAcquire(osSemaphoreId_t semaphore_id, uint32_t timeout)
{
    int32_t ret;

    ret = osSemaphoreWait(semaphore_id,  timeout);
    if (ret > 0)
        return osOK;
    else if (ret == 0)
        return osErrorTimeout;
    else
        return osError;
}

osMutexId_t osMutexNew(const osMutexAttr_t *attr)
{
    osMutexDef_t *mutex_def;

    attr = attr;
    mutex_def = malloc(sizeof(osMutexDef_t));
    if (mutex_def == NULL)
        return (osMutexId_t)NULL;
    return osMutexCreate (mutex_def);
}

osStatus_t osMutexAcquire(osMutexId_t mutex_id, uint32_t timeout)
{
    return osMutexWait(mutex_id,timeout);
}

osStatus_t osThreadDetach(osThreadId_t thread_id)
{
    return osThreadTerminate(thread_id);
}

/// Create and Initialize a Message Queue object.
/// \param[in]     msg_count     maximum number of messages in queue.
/// \param[in]     msg_size      maximum message size in bytes.
/// \param[in]     attr          message queue attributes; NULL: default values.
/// \return message queue ID for reference by other functions or NULL in case of error.
osMessageQueueId_t osMessageQueueNew (uint32_t msg_count, uint32_t msg_size, const osMessageQueueAttr_t *attr)
{
    int ret;
    struct mq_attr mq_stat;
    struct file *mqfile;
    char name[NUTTX_NAME_MAX];
    static unsigned int mq_number = 0U;

    mq_stat.mq_maxmsg  = msg_count;
    mq_stat.mq_msgsize = msg_size;
    mq_stat.mq_curmsgs = 0;
    mq_stat.mq_flags   = 0;

    mqfile = zalloc(sizeof(struct file));
    if (!mqfile)
        return (osMessageQueueId_t)NULL;

    snprintf(name, NUTTX_NAME_MAX, "cmsis_mq_%" PRIxPTR, mq_number++);
    ret = file_mq_open(mqfile, name, O_RDWR | O_CREAT, 0644, &mq_stat);
    if (ret < 0) {
        free(mqfile);
        _err("ERROR open %s failed, ret=0x%x \n", name,ret);
        return (osMessageQueueId_t)NULL;
    }

    return (osMessageQueueId_t)mqfile;
}

/// Get name of a Message Queue object.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return name as null-terminated string.
const char *osMessageQueueGetName (osMessageQueueId_t mq_id)
{
    struct file *mq = (struct file *)mq_id;

    return mq->f_inode->i_name;
}

/// Put a Message into a Queue or timeout if Queue is full.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \param[in]     msg_ptr       pointer to buffer with message to put into a queue.
/// \param[in]     msg_prio      message priority.
/// \param[in]     timeout       \ref CMSIS_RTOS_TimeOutValue or 0 in case of no time-out.
/// \return status code that indicates the execution status of the function.
osStatus_t osMessageQueuePut (osMessageQueueId_t mq_id, const void *msg_ptr, uint8_t msg_prio, uint32_t timeout)
{
    int ret;
    osStatus status = osOK;
    struct mq_attr mq_stat;

    if (mq_id == (osMessageQueueId_t)NULL) {
        return osErrorParameter;
    }

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return osErrorResource;

    if (0 != timeout)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = timeout/1000;
        ts2.tv_nsec = (timeout%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),timeout=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, timeout);
        ret = file_mq_timedsend((struct file *)mq_id, (FAR const char *)msg_ptr, mq_stat.mq_msgsize, msg_prio, &ts);
    }
    else
    {
        ret = file_mq_send((struct file *)mq_id, (FAR const char *) msg_ptr, mq_stat.mq_msgsize, msg_prio);
    }

    if (ret != OK) {
        _err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);
        status = osErrorOS;
    }
    return status;
}

/// Get a Message from a Queue or timeout if Queue is empty.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \param[out]    msg_ptr       pointer to buffer for message to get from a queue.
/// \param[out]    msg_prio      pointer to buffer for message priority or NULL.
/// \param[in]     timeout       \ref CMSIS_RTOS_TimeOutValue or 0 in case of no time-out.
/// \return status code that indicates the execution status of the function.
osStatus_t osMessageQueueGet (osMessageQueueId_t mq_id, void *msg_ptr, uint8_t *msg_prio, uint32_t timeout)
{
    int ret;
    struct mq_attr mq_stat;
    unsigned int prio;

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return osErrorResource;

    if (timeout != osWaitForever)
    {
        struct timespec ts;
        struct timespec ts2;
        ts2.tv_sec = timeout/1000;
        ts2.tv_nsec = (timeout%1000)*1000*1000;
        struct timespec currtime;
        ret = clock_gettime(CLOCK_REALTIME, &currtime);
        clock_timespec_add(&ts2, &currtime,&ts);
        sinfo("Waiting tp=(%d,%d),timeout=%ld\n", (int)ts.tv_sec, (int)ts.tv_nsec, timeout);
        ret = file_mq_timedreceive((struct file *)(mq_id),(FAR char *)msg_ptr, mq_stat.mq_msgsize, &prio,&ts);
    }
    else
        ret = file_mq_receive((struct file *)(mq_id),(FAR char *)msg_ptr, mq_stat.mq_msgsize, &prio);

    if (msg_prio != NULL)
        *msg_prio = (uint8_t)prio;

    if (ret == 0 || ret == mq_stat.mq_msgsize)
        return osOK;
    else if (ret == -ETIMEDOUT)
        return osEventTimeout;
    else
    {
        {_err("ret=%d,errno=%d  ERROR PLEASE CHECK!!!!!\n",ret,errno);print_backtrace();}
        return osErrorOS;
    }

    return osOK;
}

/// Get maximum number of messages in a Message Queue.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return maximum number of messages.
uint32_t osMessageQueueGetCapacity (osMessageQueueId_t mq_id)
{
    int ret;
    struct mq_attr mq_stat;

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return (uint32_t)0;
    return (uint32_t)mq_stat.mq_maxmsg;
}

/// Get maximum message size in a Memory Pool.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return maximum message size in bytes.
uint32_t osMessageQueueGetMsgSize (osMessageQueueId_t mq_id)
{
    int ret;
    struct mq_attr mq_stat;

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return (uint32_t)0;
    return (uint32_t)mq_stat.mq_msgsize;
}

/// Get number of queued messages in a Message Queue.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return number of queued messages.
uint32_t osMessageQueueGetCount (osMessageQueueId_t mq_id)
{
    int ret;
    struct mq_attr mq_stat;

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return (uint32_t)0;
    return (uint32_t)mq_stat.mq_curmsgs;
}

/// Get number of available slots for messages in a Message Queue.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return number of available slots for messages.
uint32_t osMessageQueueGetSpace (osMessageQueueId_t mq_id)
{
    int ret;
    struct mq_attr mq_stat;

    ret = file_mq_getattr((struct file *)mq_id, &mq_stat);
    if (ret < 0)
        return (uint32_t)0;
    return (uint32_t)(mq_stat.mq_maxmsg - mq_stat.mq_curmsgs);
}

/// Reset a Message Queue to initial empty state.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return status code that indicates the execution status of the function.
osStatus_t osMessageQueueReset (osMessageQueueId_t mq_id)
{
    _err("Warning!!! osMessageQueueReset is not implement\n");
    return osOK;
}

/// Delete a Message Queue object.
/// \param[in]     mq_id         message queue ID obtained by \ref osMessageQueueNew.
/// \return status code that indicates the execution status of the function.
osStatus_t osMessageQueueDelete (osMessageQueueId_t mq_id)
{
    if (file_mq_close((struct file *)mq_id) == 0)
        free(mq_id);
    return osOK;
}

/// Create and Initialize a Memory Pool object.
osMemoryPoolId_t osMemoryPoolNew (uint32_t block_count, uint32_t block_size, const osMemoryPoolAttr_t *attr) {
  osPoolId pool_id = zalloc(sizeof(osPoolDef_t));
  ASSERT(pool_id != NULL ,"osMemoryPoolNew fail");
  memcpy(&pool_id->attr,attr,sizeof(osMemoryPoolAttr_t));
  pool_id->item_sz = block_size;
  pool_id->pool_sz = block_count;
  return (osMemoryPoolId_t)osPoolCreate(pool_id);
}

/// Get name of a Memory Pool object.
const char *osMemoryPoolGetName (osMemoryPoolId_t mp_id) {
  osPoolId pool_id = (osPoolId)mp_id;
  return pool_id->attr.name;
}

/// Allocate a memory block from a Memory Pool.
void *osMemoryPoolAlloc (osMemoryPoolId_t mp_id, uint32_t timeout) {
  return osPoolAlloc((osPoolId)mp_id);
}

/// Return an allocated memory block back to a Memory Pool.
osStatus_t osMemoryPoolFree (osMemoryPoolId_t mp_id, void *block) {
  return osPoolFree((osPoolId)mp_id, block);
}

#if 0
/// Get maximum number of memory blocks in a Memory Pool.
uint32_t osMemoryPoolGetCapacity (osMemoryPoolId_t mp_id) {
  uint32_t capacity;

  if (IsIrqMode() || IsIrqMasked()) {
    capacity = svcRtxMemoryPoolGetCapacity(mp_id);
  } else {
    capacity =  __svcMemoryPoolGetCapacity(mp_id);
  }
  return capacity;
}

/// Get memory block size in a Memory Pool.
uint32_t osMemoryPoolGetBlockSize (osMemoryPoolId_t mp_id) {
  uint32_t block_size;

  if (IsIrqMode() || IsIrqMasked()) {
    block_size = svcRtxMemoryPoolGetBlockSize(mp_id);
  } else {
    block_size =  __svcMemoryPoolGetBlockSize(mp_id);
  }
  return block_size;
}

/// Get number of memory blocks used in a Memory Pool.
uint32_t osMemoryPoolGetCount (osMemoryPoolId_t mp_id) {
  uint32_t count;

  if (IsIrqMode() || IsIrqMasked()) {
    count = svcRtxMemoryPoolGetCount(mp_id);
  } else {
    count =  __svcMemoryPoolGetCount(mp_id);
  }
  return count;
}

/// Get number of memory blocks available in a Memory Pool.
uint32_t osMemoryPoolGetSpace (osMemoryPoolId_t mp_id) {
  uint32_t space;

  if (IsIrqMode() || IsIrqMasked()) {
    space = svcRtxMemoryPoolGetSpace(mp_id);
  } else {
    space =  __svcMemoryPoolGetSpace(mp_id);
  }
  return space;
}
#endif
/// Delete a Memory Pool object.
osStatus_t osMemoryPoolDelete (osMemoryPoolId_t mp_id) {
  osStatus_t status;
  osPoolId pool_id = (osPoolId)mp_id;
  status = osPoolDelete((osPoolId)mp_id);
  free(pool_id);
  return status;
}

/**
 * @brief Get the RTOS kernel tick count.
 */
uint32_t osKernelGetTickCount(void)
{
	return (uint32_t)clock_systime_ticks();
}

osStatus_t osDelayUntil(uint32_t ticks)
{
    uint32_t ct = osKernelGetTickCount();
    if (ct > ticks)
        return osErrorParameter;
    usleep(TICK2USEC(ticks - ct));
    return osOK;
}

/**
* @brief Obtains the timer name.
*
* @param timer_id Indicates the timer ID, which is obtained using osTimerNew.
* @return Returns the timer name; returns NULL in the case of an error.
* @since 1.0
* @version 1.0
*/
const char *osTimerGetName(osTimerId_t timer_id)
{
    osTimerDef_t *timer_def = (osTimerDef_t *)timer_id;
    if (timer_def)
        return (const char *)timer_def->attr.name;
    else
        return NULL;
}
