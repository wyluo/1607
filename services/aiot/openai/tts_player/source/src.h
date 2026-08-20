#ifndef _src_H_
#define _src_H_

#include "event_listener.h"
#include <stdint.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef enum {
    URL_HTTP,
    URL_FILE,
    URL_COUNT
} url_t;

typedef enum {
    SRC_CTL_GET_FILE_LENGTH,
    SRC_CTL_GET_FILE_POS
} SRC_CTL;


typedef void* (*src_open_t)(void* base);
typedef int (*src_start_t)(void *);
typedef void (*src_stop_t)(void *);
typedef void (*src_close_t)(void *);
typedef int (*src_seek_t)(void*, int);
typedef int (*src_read_t)(void*, unsigned char* buffer, unsigned int len, unsigned int* real, int* flag);
typedef int (*src_peek_t)(void*, unsigned char* buffer, unsigned int len, unsigned int* real);
typedef int (*src_is_eof_t)(void*, unsigned int* eof);
typedef int (*src_filled_t)(void* handle, uint32_t* filled);
typedef int (*src_ctl_t)(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize);


typedef struct {
    src_open_t open;
    src_close_t close;
    src_seek_t seek;
    src_start_t start;
    src_stop_t stop;
    src_read_t read;
    src_peek_t peek;
    src_ctl_t ctl;
    src_filled_t filled;
    src_is_eof_t is_eof;
} src_op_t;


typedef struct {
    void* protocol_handle;
    char url[1024];
    src_op_t src_op;
    event_listener_t* listener;
} src_ctx;


void* src_open(char* url);
void src_close(void* handle);
int src_start(void* handle);
void src_stop(void* handle);
int src_read(void* handle, unsigned char* buffer, unsigned int len, unsigned int* real, int* flag);
int src_peek(void* handle, unsigned char* buffer, unsigned int len, unsigned int* real);
int src_seek(void* handle, int pos);
int src_is_eof(void* handle, unsigned int* eof);
int src_ctl(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize);
int src_filled(void* handle, uint32_t* filled);
void src_set_eventlistener(void* handle, event_listener_t* event_listener);
int src_get_url(void* handle, char* buf, int len);

void src_unit_test();


#ifdef __cplusplus
}
#endif


#endif /* _src_H_ */
