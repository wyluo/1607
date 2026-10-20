#ifndef _SINK_INTERFACE_H_
#define _SINK_INTERFACE_H_

#include <stdint.h>

typedef int (*sink_callback_t)(void *cb_param, char* type, void* arg1, void* arg2, void* arg3);
typedef int (*sink_discard_func_t)(void* user_data, uint32_t total_samples, uint32_t remainder_samples);

typedef void* (*sink_open_t)(void* base);
typedef void (*sink_close_t)(void *handle);
typedef int (*sink_start_t)(void *handle);
typedef void (*sink_stop_t)(void *handle);
typedef int (*sink_write_t)(void *handle, unsigned char* buf, int len, uint64_t ts);
typedef int (*sink_set_callback_t)(void* handle, sink_callback_t cb, void* cb_param);
typedef int (*sink_set_t)(void* handle, char* type, void* arg1, void* arg2);
typedef int (*sink_get_t)(void* handle, char* type, uint8_t* buffer, uint32_t capacity, uint32_t* used);

typedef struct {
    int enable;
    uint8_t* dma_buff_ptr;
    uint32_t dma_buff_size;
    uint8_t* queue_buff_ptr;
    uint32_t queue_buff_size;
} sink_ext_buff_t;

typedef struct {
    char name[32];
    sink_open_t open;
    sink_close_t close;
    sink_start_t start;
    sink_stop_t stop;
    sink_write_t write;
    sink_set_callback_t set_callback;
    sink_set_t set;
    sink_get_t get;
} sink_op_t;

#endif // _SINK_INTERFACE_H_