#ifndef _NM_BASE_SINK_H_
#define _NM_BASE_SINK_H_

#include <stdint.h>
#include "sink_interface.h"
#include "sink_channel_type_def.h"

#define OP ctx->sink_op

typedef enum {
    SINK_DEV_TYPE_DAC,
    SINK_DEV_TYPE_I2S,
    SINK_DEV_TYPE_TDM,
    SINK_DEV_TYPE_AF_DAC,
    SINK_DEV_TYPE_AF_I2S,
    SINK_DEV_TYPE_COUNT,
} SINK_DEV_TYPE_E;

typedef enum {
    SINK_WORK_TYPE_ACTIVE,
    SINK_WORK_TYPE_PASSIVE,
    SINK_WORK_TYPE_COUNT,
} SINK_WORK_TYPE_E;

/*
sink
sink_adapter
sink_i2s_active sink_i2s_passive
*/

struct sink_ctx_s {
    int rate;
    int bits;
    int ch;
    int is_float;
    int vol;
    SINK_CHANNEL_TYPE_E channel_type;
    sink_ext_buff_t ext_buff;
    uint32_t trigger_threshold;

    int adpter_enable;
    SINK_DEV_TYPE_E dev_type;
    SINK_WORK_TYPE_E work_type;
    char dev_name[16];

    sink_callback_t callback;
    void* callback_param;
    sink_discard_func_t discard_func;
    void* discard_func_user_data;

    sink_op_t* sink_op;
    void* handle_sink;
};
typedef struct sink_ctx_s sink_ctx_t;

void* sink_open();
void sink_close(void* handle);
int sink_start(void* handle);
void sink_stop(void* handle);
void sink_set_callback(void* handle, sink_callback_t callback, void* callback_param);
int sink_set(void* handle, char* type, void* arg1, void* arg2);
int sink_get(void* handle, char* type, void* buffer, uint32_t capacity, uint32_t* used);
int sink_write(void *handle, unsigned char* buf, int len, uint64_t ts);

void sink_play_file(char* file_name, int sample_rate, int channel, int bits);
void sink_play_file_with_type(char* file_name, int sample_rate, int channel, int bits, int dev_type, int work_type);

#endif // _NM_BASE_SINK_H_