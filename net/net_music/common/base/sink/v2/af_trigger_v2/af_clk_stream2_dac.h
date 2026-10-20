#ifndef _AF_CLK_STREAM2_DAC_H_
#define _AF_CLK_STREAM2_DAC_H_

#include <stdint.h>
#include "sink_channel_type_def.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int enable;
    uint8_t* dma_buff_ptr;
    uint32_t dma_buff_size;
    uint8_t* queue_buff_ptr;
    uint32_t queue_buff_size;
} af_clk_stream2_dac_ext_buff_t;

typedef struct {
    int sample_rate;
    int channel;
    int bits;
    SINK_CHANNEL_TYPE_E channel_type;
    af_clk_stream2_dac_ext_buff_t ext_buff;
} af_clk_stream2_dac_config;

typedef int (*af_clk_stream2_dac_discard_func_t)(void* user_data, uint32_t total_samples, uint32_t remainder_samples);

void af_clk_stream2_dac_close(void* handle);
void* af_clk_stream2_dac_open(af_clk_stream2_dac_config config);
void af_clk_stream2_dac_stop(void* handle);
int af_clk_stream2_dac_start(void* handle);

void af_clk_stream2_dac_set_trigger(void* handle, uint64_t trigger_time);
int af_clk_stream2_dac_write(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream2_dac_write_async(void* handle, unsigned char* buffer, int buffer_size, uint64_t ts);
int af_clk_stream2_dac_avail_update(void* handle);
int af_clk_stream2_dac_filled(void* handle);
int af_clk_stream2_dac_set_vol(int vol);
int af_clk_stream2_dac_get_vol(void);
int af_clk_stream2_dac_set(char* key, void* value);
int af_clk_stream2_dac_get(char* key, void* buff, uint32_t buff_size, uint32_t* buff_used);
int af_clk_stream2_dac_is_playing(void* handle);

typedef int (*af_clk_stream2_callback_t)(void *cb_param, char* type, void* arg1, void* arg2, void* arg3);
int af_clk_stream2_dac_set_callback(void* handle, af_clk_stream2_callback_t cb, void* cb_param);

#ifdef __cplusplus
}
#endif

#endif // _AF_CLK_STREAM2_DAC_H_
