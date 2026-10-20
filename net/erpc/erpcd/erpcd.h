#ifndef _erpcd_H_
#define _erpcd_H_

#include <stdint.h>

#if defined(__cplusplus)
extern "C"
{
#endif

typedef struct erpcd_ctx_s erpcd_ctx_t;

struct erpcd_callbacks_s {
	void* opaque;
	void* (*conn_init)(void *opaque);
	void  (*conn_request)(void *ptr, const char* cmd, int seq, uint8_t* req, uint32_t req_len,  uint8_t** rsp, uint32_t* rsp_len);
	void  (*conn_destroy)(void *ptr);
	int   (*conn_is_alive)(void *ptr);
};
typedef struct erpcd_callbacks_s erpcd_callbacks_t;


void erpcd_close(void* handle);
void* erpcd_open();
int erpcd_start(void* handle, int port);
void erpcd_stop(void* handle);

int erpcd_set_callback(void *handle, erpcd_callbacks_t cbs);
int erpcd_get_conn_count(void* handle);
void* erpcd_get_conn_user_data_by_index(void* handle, int index);

int erpcd_send_cmd(void* handle, const char * cmd_type, uint8_t *data, uint32_t len);

#if defined(__cplusplus)
}
#endif

#endif // _erpcd_H