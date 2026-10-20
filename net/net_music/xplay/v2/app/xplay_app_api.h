#ifndef _PAIRING_SVR_API_H_
#define _PAIRING_SVR_API_H_

#include <stdint.h>

typedef struct {
    int value;
} xplay_app_api_param_t;

int xplay_app_api_run(xplay_app_api_param_t* param);
void xplay_app_api_stop();

typedef void (*xplay_app_api_cb_t)(void* userdata, char* evt, void* arg1, void* arg2, void* arg3);
int xplay_app_api_set_cb(xplay_app_api_cb_t cb, void* param);
int xplay_app_api_set(char* type, void* arg1, void* arg2, void* arg3);
int xplay_app_api_get(char* type, uint8_t* buffer, uint32_t buffer_len, uint32_t* used);
int xplay_app_api_do_action(char* type, void** param, int param_count, void *result, int result_len, int *used_result_len);

#endif // _PAIRING_SVR_API_H_