#ifndef _WEBSVR_API_H_
#define _WEBSVR_API_H_

#include "shttpd.h"

int websvr_api_run();
void websvr_api_release();
int websvr_api_set(char* type, void* arg1, void* arg2);
int websvr_api_is_running();
int websvr_api_register_uri(const char *uri, shttpd_callback_t callback, void *user_data);
void websvr_api_show_register_uri_list();

#endif // _WEBSVR_API_H_
