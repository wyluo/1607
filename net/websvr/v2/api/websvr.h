#ifndef _WEBSVR_H_
#define _WEBSVR_H_

#include "shttpd.h"

void* websvr_open();
void websvr_close(void* handle);
int websvr_start(void* handle);
void websvr_stop(void* handle);
int websvr_register_uri(void* handle, const char *uri, shttpd_callback_t callback, void *user_data);
void websvr_show_register_uri_list(void* handle);
int websvr_set_opt(void* handle, const char *opt, char *val);

//websvr callback
typedef enum {
    WEBSVR_CONNECTION_ERROR=2,    /* Server closed the connection */
    WEBSVR_MORE_POST_DATA=4,      /* buff has incomplete data */
}websvr_cb_status_flags_e;

typedef struct {
    void* priv;            /* Private! Do not touch! */
    void* user_data;       /* Data from register_uri() */
    char* buff;         /* data */
    uint32_t buff_len;     /* data len */
    uint32_t buff_readed;  /* read len */
    websvr_cb_status_flags_e flags;
}websvr_arg_t;

typedef void (*websvr_callback_t)(websvr_arg_t* arg);
int websvr_register_uri2(void* handle, const char *uri, websvr_callback_t callback, void *user_data);
void* websvr_arg_get_state(websvr_arg_t* arg);
void websvr_arg_set_state(websvr_arg_t* arg, void* state);
const char* websvr_arg_get_env(websvr_arg_t* arg, const char* name);
int websvr_arg_get_var(const char *var, const char *buf, int buf_len, char *value, int value_len);
const char *websvr_arg_get_header(websvr_arg_t *arg, const char *header_name);
int websvr_arg_get_header_var(const char *var, const char *buf, int buf_len, char *value, int value_len);
int websvr_arg_add_response(websvr_arg_t* arg, const char *fmt, ...);
int websvr_arg_response_end(websvr_arg_t* arg);

#endif // _WEBSVR_H_
