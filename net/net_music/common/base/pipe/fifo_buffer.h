#ifndef _FIFO_BUFFER_H_
#define _FIFO_BUFFER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void *fifo_buffer_open(uint32_t buf_size);
void  fifo_buffer_close(void* handle);
void  fifo_buffer_reset(void* handle);
int   fifo_buffer_write(void* handle, uint8_t* buffer, uint32_t length);
int   fifo_buffer_read(void* handle, uint8_t* buffer, uint32_t length);
int   fifo_buffer_filled_length(void* handle); // data length filled within fifo
int   fifo_buffer_available_length(void* handle); // available space

#ifdef __cplusplus
}
#endif

#endif // _FIFO_BUFFER_H_