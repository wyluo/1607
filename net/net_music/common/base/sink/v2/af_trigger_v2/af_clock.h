#ifndef _af_clock_H_
#define _af_clock_H_


typedef void (*af_clock_callback_t)(void* callback_param, char* event, void* event_param);

int af_clock_global_init();
void af_clock_global_release();

void af_clock_stop(void* handle);
void af_clock_close(void* handle);
void* af_clock_open(uint32_t sample_rate, uint8_t depth, uint8_t ch_num, uint32_t dma_cb_len, int dma_ch);
int af_clock_start(void* handle);
int af_clock_adjust(void *handle);
void af_clock_set_next_playtime(void* handle, uint64_t playtime);

void af_clock_update_last_dma_tsf(void* handle);
uint64_t af_clock_get_last_dma_int_time(void* handle);

void af_clock_set_callback(void *handle, af_clock_callback_t callback, void* callback_param);

uint64_t af_clock_get_cur_tsf();
uint32_t af_clock_get_cur_tsf_ms();
int af_clock_get_cur_tsf2(uint32_t* high, uint32_t* low);

void af_clock_reset(void *handle);
int af_clock_set_trigger_time(void* handle, uint64_t trigger_time);
uint64_t af_clock_get_last_dma_int_tsf();
void af_clock_update_wifitsf();
void af_clock_wifitsf_timer_set(uint64_t time);

#endif //_af_clock_H_