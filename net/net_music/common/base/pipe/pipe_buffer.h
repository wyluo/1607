#ifndef _PIPE_BUFFER_H_
#define _PIPE_BUFFER_H_


#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void* pipe_buffer_open(int size);
void* pipe_buffer_open2(int size, uint8_t* external_buffer);
void pipe_buffer_close(void* handle);

int pipe_buffer_write_writable(void* handle, unsigned char* buff, unsigned int len, int* writed);
int pipe_buffer_write(void* handle, unsigned char *buff, unsigned int len);
int pipe_buffer_write_sync(void* handle, unsigned char *buff, unsigned int len, int timeout_ms);
int pipe_buffer_write_front(void* handle, unsigned char* buff, unsigned int len);

int pipe_buffer_read_readable(void* handle, unsigned char* buff, unsigned int len, int* readed);
int pipe_buffer_read(void* handle, unsigned char *buff, unsigned int len);
int pipe_buffer_peek(void* handle, unsigned char *buff, unsigned int len);

void pipe_buffer_reset(void* handle);
int pipe_buffer_available_length(void* handle);
int pipe_buffer_filled_length(void* handle);
int pipe_buffer_drop(void* handle, unsigned int len);

#ifdef __cplusplus
}
#endif

#endif //_PIPE_BUFFER_H_