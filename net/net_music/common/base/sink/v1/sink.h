#ifndef _SINK_H_
#define _SINK_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*sink_callback_t)(void* user_data, uint8_t* buf, uint32_t len, void* param);
typedef int (*sink_discard_func_t)(void* user_data, uint32_t total_samples, uint32_t remainder_samples);

typedef void* (*sink_open_t)(unsigned int sample_rate, int channel, int sample_size);
typedef void (*sink_close_t)(void *handle);
typedef int (*sink_start_t)(void *handle);
typedef void (*sink_stop_t)(void *handle);
typedef int (*sink_write_t)(void *handle, unsigned char* buf, int len);
typedef int (*sink_write_timestamp_t)(void *handle, unsigned char* buf, int len, uint64_t timestamp);
typedef int (*sink_pause_t)(void *handle);
typedef int (*sink_resume_t)(void *handle);
typedef int (*sink_volume_get_t)();
typedef void (*sink_volume_set_t)(int vol);
typedef int (*sink_volume_level_get_t)(int* get_level);
typedef int (*sink_volume_level_set_t)(int set_level);
typedef int (*sink_disable_soft_volume_t)(int disable);
typedef int (*sink_avail_update_t)(void* handle);
typedef int (*sink_filled_t)(void* handle);
typedef int (*sink_set_callback_t)(void* handle, sink_callback_t cb, void* cb_param);
typedef int (*sink_set_t)(char* key, void* value);
typedef int (*sink_get_t)(char* key, void* buff, uint32_t buff_size, uint32_t* buff_used);
typedef int (*sink_is_playing_t)(void* handle);

typedef struct {
    char name[32];
    sink_open_t open;
    sink_close_t close;
    sink_start_t start;
    sink_stop_t stop;
    sink_write_t write;
    sink_write_timestamp_t write_timestamp;
    sink_pause_t pause;
    sink_resume_t resume;
    sink_volume_get_t volume_get;
    sink_volume_set_t volume_set;
    sink_volume_level_get_t volume_level_get;
    sink_volume_level_set_t volume_level_set;
    sink_disable_soft_volume_t disable_soft_volume;
    sink_avail_update_t avail_update;
    sink_filled_t sink_filled;
    sink_set_callback_t set_callback;
    sink_set_t set;
    sink_get_t get;
    sink_is_playing_t is_playing;
} sink_op_t;

void* sink_open_type_timeout(int sample_rate, int channel, int sample_size, char* type, int timeout);
void* sink_open_timeout(int sample_rate, int channel, int sample_size, int timeout);
void* sink_open_with_type(int sample_rate, int channel, int sample_size, char* type);
void* sink_open(int sample_rate, int channel, int sample_size);
void sink_close(void* handle);
int sink_start(void* handle);
void sink_stop(void* handle);
int sink_write(void *handle, unsigned char* buf, int len);
int sink_write_timestamp(void *handle, unsigned char* buf, int len, uint64_t timestamp);
int sink_pause(void* handle);
int sink_resume(void* handle);
int sink_volume_get();
void sink_volume_set(int vol);
int sink_volume_level_get(int* get_level);
int sink_volume_level_set(int set_level);
int sink_disable_soft_volume(int disable);
int sink_avail_update(void* handle);
int sink_filled(void* handle);
char* sink_name(void* handle);
void sink_play_file(char* file_name, int sample_rate, int channel, int sample_size);
void sink_play_file2(char *file_name, int sample_rate, int channel, int sample_size, char* type);
int sink_set_callback(void* handle, sink_callback_t cb, void* cb_param);
int sink_volume_get_by_type(char* type);
void sink_volume_set_by_type(char* type, int vol);
int sink_volume_level_get_by_type(char* type, int* get_level);
int sink_volume_level_set_by_type(char* type, int set_level);
int sink_disable_soft_volume_by_type(char* type, int disable);
int sink_set(char* type, char* key, void* value);
int sink_get(char* type, char* key, void* buff, uint32_t buff_size, uint32_t* buff_used);
int sink_is_playing(void* handle);

#ifdef __cplusplus
}
#endif


#endif /* _SINK_H_ */
