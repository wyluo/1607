#ifndef _WEBSVR_MONITOR_PRIV_H_
#define _WEBSVR_MONITOR_PRIV_H_

#include "easy_thread.h"
#include "websvr_monitor.h"

typedef struct {
    uint32_t last_check_time;
} websvr_monitor_net_t;

typedef struct {
    uint32_t last_check_time;
} websvr_monitor_system_t;

typedef struct {
    easy_thread_ctx_t* thread_handle;
    websvr_monitor_event_callback_t cb;
    void* cb_param;

    websvr_monitor_net_t monitor_net;
    websvr_monitor_system_t monitor_system;
} websvr_monitor_ctx_t;

int websvr_monitor_net_init(websvr_monitor_ctx_t* ctx);
void websvr_monitor_net_release(websvr_monitor_ctx_t* ctx);
void websvr_monitor_net(websvr_monitor_ctx_t* ctx, int check_rate_ms);
int websvr_monitor_net_set(websvr_monitor_ctx_t* ctx, char* type, void* arg1, void* arg2);

void websvr_monitor_system(websvr_monitor_ctx_t* ctx, int check_rate_ms);

#endif  // _WEBSVR_MONITOR_PRIV_H_