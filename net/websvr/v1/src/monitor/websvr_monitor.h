#ifndef _WEBSVR_MONITOR_H_
#define _WEBSVR_MONITOR_H_

#include <stdint.h>

// event
#define WM_EVENT_NET_CONNECTED "net_connected"
#define WM_EVENT_NET_DISCONNECTED "net_disconnected"

typedef int (*websvr_monitor_event_callback_t)(char* event, void* event_param1, void* event_param2, void* cb_param);

void* websvr_monitor_open();
void websvr_monitor_close(void* handle);
int websvr_monitor_start(void* handle);
void websvr_monitor_stop(void* handle);
int websvr_monitor_set_event_callback(void* handle, websvr_monitor_event_callback_t callback, void* callback_param);

#endif  //_WEBSVR_MONITOR_H_