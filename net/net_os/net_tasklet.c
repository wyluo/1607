#include "net_tasklet.h"
#include "net_debug.h"

#ifndef NET_TASKLET_TASK_SZ
// #define NET_TASKLET_TASK_SZ (0x2000)
#define NET_TASKLET_TASK_SZ (0x1000)
#endif
#define NET_TASKLET_QUEUE_SIZE (10)

void net_tasklet_handler(void const *argument);

osMessageQId tasklet_msg_id = NULL;
static osThreadId net_tasklet_thread_id = NULL;

typedef osMutexId_t tasklet_lock;
static tasklet_lock tasklet_lock_id;

#ifdef NET_TASKLET_IN_RAM
__ALIGNED(64) SRAM_BSS_LOC static uint32_t net_tasklet_thread_stack[NET_TASKLET_TASK_SZ/4];
#if defined(KERNEL_RTX5)
#include "rtx_os.h"
SRAM_BSS_LOC uint8_t net_tasklet_mq_data[NET_TASKLET_QUEUE_SIZE * (sizeof(uint32_t) + sizeof(osRtxMessage_t))];
#elif defined(KERNEL_FREERTOS)
SRAM_BSS_LOC uint8_t net_tasklet_mq_data[NET_TASKLET_QUEUE_SIZE * sizeof(uint32_t)];
#else
#error "Implement static MessageQ data memory"
#endif
#endif

static int net_tasklet_lock_init(tasklet_lock *lock)
{
    osMutexAttr_t mutex_attr;
    memset(&mutex_attr, 0, sizeof(osMutexAttr_t));
    mutex_attr.attr_bits = osMutexRecursive | osMutexPrioInherit;
    *lock = osMutexNew(&mutex_attr);
    return (*lock) ? 0 : -1;
}

static inline void net_tasklet_lock(tasklet_lock lock)
{
    osMutexAcquire(lock, osWaitForever);
}

static inline void net_tasklet_unlock(tasklet_lock lock)
{
    osMutexRelease(lock);
}

void tasklet_kill_impl(struct tasklet_struct *t)
{
    net_tasklet_lock(tasklet_lock_id);
    (t)->handler = NULL;
    (t)->para = 0;
    (t)->tasklet_pending = N_TRUE;
    net_tasklet_unlock(tasklet_lock_id);
}

void net_tasklet_init(void)
{
    osMessageQueueAttr_t tasklet_queue_attr = {0};
    osThreadAttr_t net_task_attr = {0};

    if (!tasklet_lock_id)
        net_tasklet_lock_init(&tasklet_lock_id);

    if (!net_tasklet_thread_id) {
#ifdef NET_TASKLET_IN_RAM
        net_task_attr.stack_mem = &net_tasklet_thread_stack[0];
#endif
        net_task_attr.name = "net_tasklet";
        net_task_attr.stack_size = NET_TASKLET_TASK_SZ;
        net_task_attr.priority = osPriorityHigh;
        net_tasklet_thread_id = osThreadNew((osThreadFunc_t)net_tasklet_handler, NULL, &net_task_attr);
    }

    if (net_tasklet_thread_id) {
        if (!tasklet_msg_id) {
            tasklet_queue_attr.name = "net_tasklet queue";
#ifdef NET_TASKLET_IN_RAM
            tasklet_queue_attr.mq_mem = net_tasklet_mq_data;
            tasklet_queue_attr.mq_size = sizeof(net_tasklet_mq_data);
#endif
            tasklet_msg_id = osMessageQueueNew(NET_TASKLET_QUEUE_SIZE, sizeof(uint32_t), &tasklet_queue_attr);
            osSignalSet(net_tasklet_thread_id, 0x01);
        }
    }

    if (!net_tasklet_thread_id || !tasklet_msg_id || !tasklet_lock_id) {
        printk(KERN_ERR, "%s ERROR!! net_tasklet_thread_id:%p, tasklet_msg_id:%p, tasklet_lock_id:%p\n",
               __func__, net_tasklet_thread_id, tasklet_msg_id, tasklet_lock_id);
    }
}

void net_tasklet_uinit(void)
{
    //do nothing
}

void net_tasklet_handler(void const *argument)
{
    struct tasklet_struct *tasklet_p = NULL;
    osEvent event;

    osSignalWait(0x01, osWaitForever);
    while (1) {
        event = osMessageGet(tasklet_msg_id, osWaitForever);
        //printk(KERN_DEBUG, "net_tasklet_handler event:0x%x tasklet:%x\n", event.status, event.value.p);
        if (event.status == osEventMessage) {
            net_tasklet_lock(tasklet_lock_id);
            tasklet_p = (struct tasklet_struct *)event.value.p;
            if (!tasklet_p->handler) {
                /* when tasklet_kill(), keep tasklet_pending N_TRUE */
                net_tasklet_unlock(tasklet_lock_id);
                continue;
            }
            tasklet_p->tasklet_pending = N_FALSE;
            tasklet_p->handler(tasklet_p->para);
            net_tasklet_unlock(tasklet_lock_id);
        }
    }

    osThreadExit();
}
