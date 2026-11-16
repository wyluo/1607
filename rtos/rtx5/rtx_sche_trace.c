#include "rtx_lib.h"
#include "hal_trace.h"
#include "hal_timer.h"


#ifdef RTX_THREAD_INFO_TRC
#include "app_utils.h"

#define MAX_THREAD_HISTORY 20

typedef struct {
    osThreadId_t thread_id;
    const char* thread_name;
    uint32_t in_time;
    uint32_t out_time;
    uint32_t run_time;
    uint8_t state;
    osPriority_t priority;
    uint8_t valid;
} ThreadHistory;

static ThreadHistory thread_history[MAX_THREAD_HISTORY];
static uint8_t history_index = 0;

void init_thread_history(void) {
    memset(thread_history, 0, sizeof(thread_history));
    history_index = 0;
}

void osRtxSchedulerHook(os_thread_t *thread) {

    if (thread != NULL) {
        uint8_t idx = history_index;
        history_index = (history_index + 1) % MAX_THREAD_HISTORY;

        thread_history[idx].thread_id = thread;
        thread_history[idx].thread_name = (char *)thread->name;
        thread_history[idx].in_time  = thread->swap_in_time;
        thread_history[idx].out_time = thread->swap_out_time;
        thread_history[idx].run_time = thread->swap_out_time - thread->swap_in_time;
        thread_history[idx].state = thread->state;
        thread_history[idx].priority = thread->priority;
        thread_history[idx].valid = 1;
    }
}

void print_thread_history(void) {
    // app_sysfreq_req(APP_SYSFREQ_USER_RTX_INFO, APP_SYSFREQ_208M);

    uint32_t lock = int_lock();
    REL_TRACE_NOTS(0,"Last %d Thread Execution History:", MAX_THREAD_HISTORY);
    REL_TRACE_NOTS(0,"------------------------------------------------------------------");
    REL_TRACE_NOTS(0,"| %-8s | %-16s | %-6s | %-6s | %-9s | %-9s | %-9s |",
                    "ID", "Name", "State", "Prio", "in", "out", "run");
    REL_TRACE_NOTS(0,"------------------------------------------------------------------");

    for (int i = 0; i < MAX_THREAD_HISTORY; i++) {
        int idx = (history_index - 1 - i + MAX_THREAD_HISTORY) % MAX_THREAD_HISTORY;
        ThreadHistory *h = &thread_history[idx];

        if (!h->valid) continue;

        const char *thread_st_str;
        switch (h->state) {
            case osRtxThreadInactive:
                thread_st_str = "INACTIVE";
                break;
            case osRtxThreadReady:
                thread_st_str = "READY";
                break;
            case osRtxThreadRunning:
                thread_st_str = "RUNNING";
                break;
            case osRtxThreadTerminated:
                thread_st_str = "TERMINAT";
                break;
            case osRtxThreadWaitingDelay:
                thread_st_str = "WAIT_DLY";
                break;
            case osRtxThreadWaitingJoin:
                thread_st_str = "WAIT_JOIN";
                break;
            case osRtxThreadWaitingThreadFlags:
                thread_st_str = "WAIT_FLAG";
                break;
            case osRtxThreadWaitingEventFlags:
                thread_st_str = "WAIT_EVE";
                break;
            case osRtxThreadWaitingMutex:
                thread_st_str = "WAIT_MUT";
                break;
            case osRtxThreadWaitingSemaphore:
                thread_st_str = "WAIT_SEM";
                break;
            case osRtxThreadWaitingMemoryPool:
                thread_st_str = "WAIT_MEM";
                break;
            case osRtxThreadWaitingMessageGet:
                thread_st_str = "WAIT_MGET";
                break;
            case osRtxThreadWaitingMessagePut:
                thread_st_str = "WAIT_MPUT";
                break;
            default:
                thread_st_str = "BAD";
                break;
        }

        REL_TRACE_NOTS(0,"| %08X | %-16s | %-6s | %8u | %9uus | %9uus | %9uus|",
               (uint32_t)h->thread_id,
               h->thread_name ? h->thread_name : "N/A",
               thread_st_str,
               h->priority,
               HWTICKS_TO_US(h->in_time),
               HWTICKS_TO_US(h->out_time),
               HWTICKS_TO_US(h->run_time));
    }
    REL_TRACE_NOTS(0,"------------------------------------------------------------------");
    int_unlock(lock);

    // app_sysfreq_req(APP_SYSFREQ_USER_RTX_INFO, APP_SYSFREQ_32K);
}
#endif
