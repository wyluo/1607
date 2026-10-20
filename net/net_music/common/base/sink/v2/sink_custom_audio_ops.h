#ifndef _SINK_CUSTOM_AUDIO_OPS_H_
#define _SINK_CUSTOM_AUDIO_OPS_H_

#include <stdint.h>
#include "sink_channel_type_def.h"

typedef int (*sink_custom_audio_proc_func_t)(char* type, void** params, uint32_t param_count, void* result, uint32_t result_len);

typedef struct {
    int af_stream_id;
    int sample_rate;
    int channel;
    int bits;
    SINK_CHANNEL_TYPE_E channel_type;
    int frame_size;
} sink_custom_audio_rt_attr_t;

typedef struct {
    char name[32];
    sink_custom_audio_rt_attr_t runtime_attr;
    sink_custom_audio_proc_func_t process_func;
} sink_custom_audio_ops_t;

sink_custom_audio_ops_t* sink_custom_audio_get_ops();
int sink_custom_audio_set_ops(sink_custom_audio_ops_t* ops);

#endif  // _SINK_CUSTOM_AUDIO_OPS_H_
