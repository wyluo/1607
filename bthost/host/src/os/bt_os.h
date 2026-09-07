#ifndef __BT_OS_H__
#define __BT_OS_H__
#include <stdbool.h>
#include <stdint.h>

#ifndef BT_OFFSETOF
#define BT_OFFSETOF(type, member) ((unsigned int) &((type*) 0)->member)
#endif

#define BT_CONTAINER_OF(ptr, type, member) \
    ((type*) ((char*) ptr - BT_OFFSETOF(type, member)))

#define BT_UNUSED  __attribute__((unused))

// #define assert LOG_ASSERT
typedef void (*bt_os_func) (void* arg);
typedef bt_os_func bt_timer_func;
typedef bt_os_func bt_thread_func;

#define BT_MSG_QUEUE_WATI_FOREVER 0xFFFFFFFFU

typedef enum
{
    BT_OS_PRIORITY_NORAML,
    BT_OS_PRIORITY_BELOW_NORAML,
    BT_OS_PRIORITY_ABOVE_NORAML,
    BT_OS_PRIORIIY_HIGH,
} bt_os_priority_e;

typedef enum
{
    BT_OS_THREAD_ATTR_DETACHED,
    BT_OS_THREAD_ATTR_JOINABLE,
} bt_os_thread_attr_e;

typedef enum
{
    BT_OS_MUTEX_RECURSIVE = 0x01,
    BT_OS_MUTEX_PRIOINHERIT = 0x02,
    BT_OS_MUTEX_ROBUST = 0x08,
} bt_os_mutex_type_e;

typedef enum
{
    BT_OS_SYSFREQ_USER_THREAD = 0,
    BT_OS_SYSFREQ_USER_HCI,
    BT_OS_SYSFREQ_USER_SCAN,
    BT_OS_SYSFREQ_USER_SNOOP,
    BT_OS_SYSFREQ_USER_ENCRYPTION_CALC,
    BT_OS_SYSFREQ_USER_MAX,
} bt_os_sys_freq_user_e;

typedef enum {
    BT_OS_SYS_FREQ_32K,
    BT_OS_SYS_FREQ_3M,
    BT_OS_SYS_FREQ_6M,
    BT_OS_SYS_FREQ_12M,
    BT_OS_SYS_FREQ_13M,
    BT_OS_SYS_FREQ_15M,
    BT_OS_SYS_FREQ_18M,
    BT_OS_SYS_FREQ_21M,
    BT_OS_SYS_FREQ_24M,
    BT_OS_SYS_FREQ_26M,
    BT_OS_SYS_FREQ_30M,
    BT_OS_SYS_FREQ_36M,
    BT_OS_SYS_FREQ_42M,
    BT_OS_SYS_FREQ_48M,
    BT_OS_SYS_FREQ_52M,
    BT_OS_SYS_FREQ_60M,
    BT_OS_SYS_FREQ_72M,
    BT_OS_SYS_FREQ_78M,
    BT_OS_SYS_FREQ_84M,
    BT_OS_SYS_FREQ_96M,
    BT_OS_SYS_FREQ_104M,
    BT_OS_SYS_FREQ_120M,
    BT_OS_SYS_FREQ_144M,
    BT_OS_SYS_FREQ_168M,
    BT_OS_SYS_FREQ_192M,
    BT_OS_SYS_FREQ_208M,
} bt_os_sys_freq_e;

typedef enum
{
    BT_OS_STATUS_OK,
    BT_OS_STATUS_ERROR,
    BT_OS_STATUS_TIMEOUT,
    BT_OS_STATUS_RESOURCE,
    BT_OS_STATUS_ERROR_PARAM,
    BT_OS_STATUS_ERROR_NO_MEM,
    BT_OS_STATUS_ERROR_ISR,
    BT_OS_STATUS_ERROR_SAFE_CLASS,

    BT_OS_STATUS_ERROR_NOT_INITED,
    BT_OS_STATUS_ERROR_INVALID_STATE,
    BT_OS_STATUS_ERROR_UNDEF_BEHAVIOR,
    BT_OS_STATUS_ERROR_RESERVED,
} bt_os_status_e;

typedef struct
{
    const char*             name;
    uint32_t                stack_size;
    bt_os_thread_attr_e     attr_bits;
    bt_os_priority_e        priority;
} bt_thread_attr_t;

typedef void* bt_mutex_t;
typedef void* bt_sema_t;
typedef void* bt_thread_t;
typedef void* bt_timer_t;
typedef void* bt_msg_queue_t;
typedef void* bt_evt_flag_t;

bt_mutex_t bt_mutex_new(char* name);
bool bt_mutex_lock(bt_mutex_t lock);
bool bt_mutex_unlock(bt_mutex_t lock);
bool bt_mutex_destroy(bt_mutex_t lock);

bt_sema_t bt_sema_new(char* name, uint32_t max_count, uint32_t init_count);
bt_os_status_e bt_sema_acquire_with_lock(bt_sema_t sema, bt_mutex_t mutex, bool wait);
bt_os_status_e bt_sema_acquire(bt_sema_t sema, bool wait);
bt_os_status_e bt_sema_release(bt_sema_t sema);
bt_os_status_e bt_sema_destroy(bt_sema_t sema);
uint32_t bt_sema_get_count(bt_sema_t sema);

bt_timer_t bt_timer_new(bt_timer_func func, bool repeat, void* arg, char* name);
bt_os_status_e bt_timer_start(bt_timer_t timer, uint32_t time_out);
bt_os_status_e bt_timer_stop(bt_timer_t timer);
bt_os_status_e bt_timer_destroy(bt_timer_t timer);
uint32_t bt_timer_is_running(bt_timer_t timer);

bt_thread_t bt_thread_new(bt_thread_func func, void* args, bt_thread_attr_t* attr);
bt_thread_t bt_thread_get_id(void);

//const osMessageQueueAttr_t *attr
bt_msg_queue_t bt_msg_queue_new(uint32_t msg_count, uint32_t msg_size, const char* name);
bt_os_status_e bt_msg_queue_put(bt_msg_queue_t mq, void* msg);
bt_os_status_e bt_msg_queue_get(bt_msg_queue_t mq, void* msg, uint32_t time_out);
uint32_t bt_msg_queue_get_space(bt_msg_queue_t mq);
uint32_t bt_msg_queue_get_count(bt_msg_queue_t mq);
bt_os_status_e bt_msg_queue_delete(bt_msg_queue_t mq);

bt_evt_flag_t bt_event_flag_new(void);
uint32_t bt_event_flag_wait(bt_evt_flag_t evt, uint32_t flag, uint32_t timeout);
uint32_t bt_event_flag_get(bt_evt_flag_t evt);
void bt_event_flag_set(bt_evt_flag_t evt, uint32_t flag);
void bt_event_flag_clear(bt_evt_flag_t evt, uint32_t flag);
bt_os_status_e bt_event_flag_delete(bt_evt_flag_t evt);

void bt_delay(uint32_t ms);
uint64_t bt_get_timestamp_us(void);
uint32_t bt_get_timestamp_ms(void);

void bt_sysfreq_req(bt_os_sys_freq_user_e user, bt_os_sys_freq_e freq);

#endif //__BT_OS_H__