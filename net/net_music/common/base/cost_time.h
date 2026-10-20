#ifndef _COST_TIME_H_
#define _COST_TIME_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdint.h>

typedef struct {
    uint64_t start_time;
    int cost_time;
} timecost_t;

int timecost_start_init(void **handle);
int timecost_end_release(void **handle);
int timecost_start(timecost_t *cost);
int timecost_end(timecost_t *cost);

#define DBG_COSTTIME_START                                 \
    void *handle_timecost = NULL;                          \
    int cost_time = timecost_start_init(&handle_timecost); \
    TRACE(0, "%s|%d|TIMECOST START", __func__, __LINE__);

#define DBG_COSTTIME_END                                \
    cost_time = timecost_end_release(&handle_timecost); \
    TRACE(0, "%s|%d|costtime:%d", __func__, __LINE__, cost_time);


typedef struct {
    char* tag;
    uint32_t count;
    uint32_t sum;
    uint32_t last_time;
    uint32_t max;
    uint32_t min;

    timecost_t once_cost;
} time_stat_info_t;

void time_stat_monitor(time_stat_info_t* info, uint32_t interval_ms);
void time_stat_start(char* tag, time_stat_info_t* info);
void time_stat_end(time_stat_info_t* info);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif // _COST_TIME_H_