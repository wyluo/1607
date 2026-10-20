#ifndef _af_clk_stream_H_
#define _af_clk_stream_H_

#include <stdint.h>

typedef int (*af_clk_stream_discard_func_t)(void* user_data, uint32_t total_samples, uint32_t remainder_samples);

void af_clk_stream_close(void* handle);
void* af_clk_stream_open(unsigned int sample_rate, int channel, int format_size);
void af_clk_stream_set_trigger(void* handle, uint64_t trigger_time);
int af_clk_stream_write(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream_write_async(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream_avail_update(void* handle);
int af_clk_stream_filled(void* handle);
int af_clk_stream_set_vol(int vol);
int af_clk_stream_get_vol();
int af_clk_stream_set(char* key, void* value);
int af_clk_stream_get(char* key, void* buff, uint32_t buff_size, uint32_t* buff_used);
int af_clk_stream_is_playing(void* handle);
typedef int (*af_clk_stream_callback_t)(void* user_data, uint8_t* buf, uint32_t len, void* param);
int af_clk_stream_set_callback(void* handle, af_clk_stream_callback_t cb, void* cb_param);
#endif // _af_clk_stream_H_