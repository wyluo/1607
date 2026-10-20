#ifndef _TIME_UTILS_H_
#define _TIME_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
//GETTIMEOFDAY
#include "posix_porting.h"

#ifndef gettimeofday
#define gettimeofday(t, z) GETTIMEOFDAY(t, z)
#endif

#define PAC_TIM_TSF_TIMER_LOW (0x82C00E00 + 0x38)
#define PAC_TIM_TSF_TIMER_HIGH (0x82C00E00 + 0x3C)
#define HW_READ_REG(_Reg) (*((volatile unsigned int*)(_Reg)))

#define SIMPLE_TIMER_FRAMEWORK(time_s) \
    static uint32_t last_time = 0; \
    uint32_t current_time = time_utils_now_ms2(); \
    if (last_time == 0) { last_time = current_time; } \
    if (current_time < last_time) { return; } \
    uint32_t timeout_ms = time_s * 1000; \
    if (current_time >= last_time && current_time - last_time < timeout_ms) { return; } \
    last_time = current_time;

#define SIMPLE_TIMER_FRAMEWORK_MS(time_ms) \
    static uint32_t last_time = 0; \
    uint32_t current_time = time_utils_now_ms2(); \
    if (last_time == 0) { last_time = current_time; } \
    if (current_time < last_time) { return; } \
    if (current_time >= last_time && current_time - last_time < time_ms) { return; } \
    last_time = current_time;

#define SIMPLE_TIMER_FRAMEWORK_MS_RET(time_ms, ret_value) \
    static uint32_t last_time = 0; \
    uint32_t current_time = time_utils_now_ms2(); \
    if (last_time == 0) { last_time = current_time; } \
    if (current_time < last_time) { return ret_value; } \
    if (current_time >= last_time && current_time - last_time < time_ms) { return ret_value; } \
    last_time = current_time;


int get_tfs_time(unsigned int* high, unsigned int* low);

void delay_ms(int ms);
int str2time(char* buf, int len, int* time);
int time2str(int time, char* buf, int len);

uint64_t time_utils_now_us();
uint32_t time_utils_now_ms();   // It is precise, but there is a system lock, which affects other modules.
uint32_t time_utils_now_ms2();  // It is not precise, but there is no system lock, and it is often used for operations such as periodic queries.
uint64_t time_utils_now_us2();

typedef int (*time_utils_periodic_func_t)(void* userdata);
int time_utils_periodic_execution(uint32_t interval, uint32_t* last_check_time, time_utils_periodic_func_t func, void* userdata);

typedef int (*time_utils_periodic_func2_t)(void* userdata, uint32_t interval);
int time_utils_periodic_execution2(uint32_t interval, uint32_t* last_check_time, time_utils_periodic_func2_t func, void* userdata);

int build_date_str_to_num(char* time_str, uint64_t* time_num);

uint32_t time_until_next_periodic(uint32_t interval, uint32_t last_check_time);

#ifdef __cplusplus
}
#endif

#endif /* _TIME_UTILS_H_ */
