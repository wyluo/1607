#ifndef _API_H_
#define _API_H_

void api_defalut_userdata(char* req, void* content);
int api_request(char* req, void* userdata, void* out, int *ptr_is_running);

void api_set_proxy(char* ip, int port);
void api_remove_proxy();

#endif  //_API_H_