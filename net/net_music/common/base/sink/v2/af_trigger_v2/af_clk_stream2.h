#ifndef _AF_CLK_STREAM2_H_
#define _AF_CLK_STREAM2_H_

#include <stdint.h>

typedef int (*af_clk_stream2_discard_func_t)(void* user_data, uint32_t total_samples, uint32_t remainder_samples);

void af_clk_stream2_close(void* handle);
void* af_clk_stream2_open(unsigned int sample_rate, int channel, int format_size);
void af_clk_stream2_stop(void* handle);
int af_clk_stream2_start(void* handle);

void af_clk_stream2_set_trigger(void* handle, uint64_t trigger_time);
int af_clk_stream2_write(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream2_write_async(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream2_avail_update(void* handle);
int af_clk_stream2_filled(void* handle);
int af_clk_stream2_set_vol(int vol);
int af_clk_stream2_get_vol(void);
int af_clk_stream2_set(char* key, void* value);
int af_clk_stream2_get(char* key, void* buff, uint32_t buff_size, uint32_t* buff_used);
int af_clk_stream2_is_playing(void* handle);

typedef int (*af_clk_stream2_callback_t)(void *cb_param, char* type, void* arg1, void* arg2, void* arg3);
int af_clk_stream2_set_callback(void* handle, af_clk_stream2_callback_t cb, void* cb_param);
#endif // _AF_CLK_STREAM2_H_