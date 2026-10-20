#ifndef _XPLAY_APP_H_
#define _XPLAY_APP_H_

#include <stdio.h>

#define XPLAY_APP_PAIRING_DEVICE_MAX    12
// #define XPLAY_APP_DEFAULT_TX_DELAY  18
#define XPLAY_APP_DEFAULT_TX_DELAY  (25 - 5 - XPLAY_TX_FRAME_DUR)  // 25ms - plc:5ms - dma_buf

typedef struct {
    uint8_t series[8];
    uint8_t device_info[24];
} xplay_app_vendor_info_t;

// scan
typedef struct {
    uint8_t mac[6];
    uint8_t detectable;
    int rssi;
    uint8_t user_data[32];
} xplay_app_device_info_t;

// pairing
typedef enum {
    XPLAY_APP_ROLE_SLAVE,
    XPLAY_APP_ROLE_MASTER,
    XPLAY_APP_ROLE_MASTER_SLAVE,
    XPLAY_APP_ROLE_MAX
} XPLAY_APP_ROLE_E;

typedef struct {
    XPLAY_APP_ROLE_E role;
    int ch_type;
    uint8_t mac[6];
} xplay_app_dev_info_t;

typedef struct {
    xplay_app_dev_info_t dev_info[XPLAY_APP_PAIRING_DEVICE_MAX];
    uint8_t dev_count;
    uint8_t master_index;
} xplay_app_paring_param_t;

// runtime info
typedef struct  {
    uint8_t mac[6];
    uint8_t role;
    uint8_t used;
    uint8_t is_online;
    int rssi;
} xplay_app_dev_rt_item_t;

typedef struct {
    xplay_app_dev_rt_item_t  rt_items[XPLAY_APP_PAIRING_DEVICE_MAX];
    int count;
} xplay_app_dev_rt_table_t;

void xplay_app_close(void* handle);
void* xplay_app_open();
int xplay_app_start(void* handle);
void xplay_app_stop(void* handle);

int xplay_app_set(void* handle, char* type, void* arg1, void* arg2, void* arg3);
int xplay_app_get(void* handle, char* type, uint8_t* buffer, uint32_t buffer_len, uint32_t* used);

typedef void (*xplay_app_evt_callback_t)(void *user_data, char* event, void* arg1, void *arg2, void *arg3);
int xplay_app_set_callback(void* handle, xplay_app_evt_callback_t cb, void *user_data);
int xplay_app_scan(void* handle, int timeout_ms, xplay_app_device_info_t* dev_list, int list_num, int* used);
int xplay_app_get_online_status(void *handle, xplay_app_dev_rt_item_t* dev_status, int list_num, int* used);
int xplay_app_set_pairing_info(void* handle, int timeout_ms, xplay_app_paring_param_t* paring_param);
int xplay_app_get_local_pairing_info(xplay_app_paring_param_t* paring_param_out);
int xplay_app_cancel_pairing(void *handle, void *param1);
int xplay_app_do_action(void* handle, char* type, void** params, int param_count, void* result, int result_len, int* used_result_len);

#endif // _XPLAY_APP_H_