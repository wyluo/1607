#ifndef _WEBSVR_H_
#define _WEBSVR_H_

#include "shttpd.h"

void* websvr_open();
void websvr_close(void* handle);
int websvr_start(void* handle);
void websvr_stop(void* handle);
int websvr_register_uri(void* handle, const char *uri, shttpd_callback_t callback, void *user_data);

#endif // _WEBSVR_H_
