#ifndef _BROADCAST_H_
#define _BROADCAST_H_

#include <stdio.h>

typedef int (*broadcast_event_callback_t)(const char* realm, const char* uri, void* userdata, void* param);

int broadcast_register(const char* realm, const char* uri, broadcast_event_callback_t callback, void* userdata);
int broadcast_unregister(const char* realm, const char* uri, broadcast_event_callback_t callback, void* userdata);
int broadcast_send(const char* realm, const char* uri, void* param, int param_len);

void* broadcast_init();
void broadcast_release(void *handle);
void broadcast_global_release();

#endif //_BROADCAST_H_

