#ifndef _ASYNC_QUEUE_H_
#define _ASYNC_QUEUE_H_

#include <stdint.h>

typedef void (*async_queue_evt_callback_t)(void* user_data, char* event, void* arg1, void* arg2, void* arg3);

void* async_queue_open();
void async_queue_close(void* handle);
int async_queue_start(void* handle);
void async_queue_stop(void* handle);
int async_queue_set(void* handle, char* type, void* arg1, void* arg2, void* arg3);
int async_queue_get(void* handle, char* type, uint8_t* buffer, uint32_t buffer_len, uint32_t* used);
int async_queue_set_callback(void* handle, async_queue_evt_callback_t cb, void* user_data);
int async_queue_push(void* handle, uint8_t* data, uint32_t data_length);

#endif  // _ASYNC_QUEUE_H_