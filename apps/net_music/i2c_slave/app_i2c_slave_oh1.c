#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "app_i2c_slave_oh1.h"
#include "hal_trace.h"
#include "xplay.h"
#ifdef FLASH_NV_FACTORY
#include "factory_user_api.h"
#endif

#ifndef CHECK_RET_BREAK
#define eprt(fmt, args...) TRACE(0, "Err:" fmt, ##args);
#define wprt(fmt, args...) TRACE(0, "Wrn:" fmt, ##args);
#define iprt(fmt, args...) TRACE(0, fmt, ##args);
#define dprt(fmt, args...) TRACE(0, fmt, ##args);
#define CHECK_RET_BREAK(cond, fmt, args...) if(cond){ eprt(fmt, ##args); break;}
#define CHECK_RET_BREAK_I(cond, fmt, args...) if(cond){ iprt(fmt, ##args); break;}
#define CHECK_RET_RETURN(cond, ret, fmt, args...) if(cond){ eprt(fmt, ##args); return ret;}
#define CHECK_RET_RETURN_NULL(cond, fmt, args...) if(cond){ eprt(fmt, ##args); return;}
#endif

#define MAX_RESPONSE_PAYLOAD_SIZE   128

enum i2c_slave_dongle_cmd {
    APP_MCU_QUERY_SDK_VERSION = 0,
    APP_MCU_QUERY_MAC_ADDR,
    APP_MCU_QUERY_ROLE_INFO,
    APP_MCU_QUERY_RSSI,
    APP_MCU_SNED_ARRAYSTATE,
    APP_MCU_CONNECT_DO_SCAN,
    APP_MCU_CONNECT_DO_ARRAY,
    APP_MCU_CONNECT_DO_ARRAY_CANCEL,
    APP_MCU_CONNECT_DO_ARRAY_REFOCUS,
    APP_MCU_CONNECT_DO_ARRAY_PLAYDELAY,
    APP_MCU_CONNECT_GET_ARRAY_INFO,
};

typedef int (*cmd_handler_t)(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);

typedef struct {
    uint32_t reg_addr;
    char* help_str;
    cmd_handler_t cmd_handler;
    void *response;
    uint32_t response_len;
} cmd_t;

static int handle_mcu_query_sdk_version(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_query_mac_addr(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_query_role_info(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_query_rssi(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_sned_arraystate(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_do_scan(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_do_array(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_do_array_cancel(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_do_array_refocus(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_do_array_playdelay(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);
static int handle_mcu_connect_get_array_info(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len);

static cmd_t g_cmd_list[] = {
    {0x01, "app_mcu_query_sdk_version", handle_mcu_query_sdk_version, NULL, 0},
    {0x02, "app_mcu_query_mac_addr", handle_mcu_query_mac_addr, NULL, 0},
    {0x03, "app_mcu_query_role_info", handle_mcu_query_role_info, NULL, 0},
    {0x04, "app_mcu_query_rssi", handle_mcu_query_rssi, NULL, 0},
    {0x05, "app_mcu_sned_arraystate", handle_mcu_sned_arraystate, NULL, 0},
    {0x11, "app_mcu_connect_do_scan", handle_mcu_connect_do_scan, NULL, 0},
    {0x12, "app_mcu_connect_do_array", handle_mcu_connect_do_array, NULL, 0},
    {0x13, "app_mcu_connect_do_array_cancel", handle_mcu_connect_do_array_cancel, NULL, 0},
    {0x14, "app_mcu_connect_do_array_refocus", handle_mcu_connect_do_array_refocus, NULL, 0},
    {0x15, "app_mcu_connect_do_array_playdelay", handle_mcu_connect_do_array_playdelay, NULL, 0},
    {0x21, "app_mcu_connect_get_array_info", handle_mcu_connect_get_array_info, NULL, 0},
};
static int cmd_count = sizeof(g_cmd_list) / sizeof(g_cmd_list[0]);
static uint8_t cmd_is_not_processed = 0x00;
static uint8_t wrong_cmd = 0xff;

static int handle_mcu_query_sdk_version(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    CHECK_RET_RETURN(!response_buffer, -1, "!response_buffer");
    CHECK_RET_RETURN(!response_len, -1, "!response_len");

    //get sdk version
    char sdk_version = 0x01;

    memcpy(response_buffer, &sdk_version, 1);
    *response_len = 1;

    return 0;
}

static int _get_wifi_addr(char* buff, uint32_t buff_len) {
    CHECK_RET_RETURN(!buff, -1, "!buff");
    CHECK_RET_RETURN(buff_len < 6, -1, "buff too small");

#ifdef FLASH_NV_FACTORY
    factory_section_wifi_t* wifi_data = factory_section_get_wifi_data();
    CHECK_RET_RETURN(!wifi_data, -1, "factory_section_get_wifi_data error");
    memcpy(buff, wifi_data->data.mac_addr, 6);

    return 0;
#else
    return -1;
#endif
}

static int handle_mcu_query_mac_addr(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    CHECK_RET_RETURN(!response_buffer, -1, "!response_buffer");
    CHECK_RET_RETURN(!response_len, -1, "!response_len");

    int ret = -1;
    char addr_str[24] = {0};
    ret = _get_wifi_addr(addr_str, sizeof(addr_str));
    CHECK_RET_RETURN(ret != 0, -1, "_get_wifi_addr error");
    memcpy(response_buffer, addr_str, 6);
    *response_len = 6;

    return 0;
}

static int handle_mcu_query_role_info(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_query_rssi(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_sned_arraystate(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_do_scan(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_do_array(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_do_array_cancel(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_do_array_refocus(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_do_array_playdelay(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

static int handle_mcu_connect_get_array_info(char* in_arg, int arg_len, char* response_buffer, uint32_t* response_len)
{
    return -1;
}

void app_user_i2c_slave_oh1_writable_process(uint32_t reg_addr, void** buf, uint32_t* len)
{
    for (int i = 0; i < cmd_count; i++) {
        if (reg_addr == g_cmd_list[i].reg_addr) {
            if(g_cmd_list[i].response && g_cmd_list[i].response_len) {
                *buf = g_cmd_list[i].response;
                *len = g_cmd_list[i].response_len;
            } else if (g_cmd_list[i].response) {
                *buf = &cmd_is_not_processed;
                *len = sizeof(cmd_is_not_processed);
            } else {
                *buf = &wrong_cmd;
                *len = sizeof(wrong_cmd);
            }
        }
    }
}

void app_user_i2c_slave_oh1_process_tx_data(void* rx_data, uint32_t size)
{
    for (int i = 0; i < cmd_count; i++) {
        if (rx_data == g_cmd_list[i].response) {
            free(g_cmd_list[i].response);
            g_cmd_list[i].response = NULL;
            g_cmd_list[i].response = 0;
            break;
        }
    }
}

static int handle_rx_data(uint8_t reg_addr, char* in_arg, int arg_len)
{
    for (int i = 0; i < cmd_count; i++) {
        if (reg_addr == g_cmd_list[i].reg_addr && g_cmd_list[i].cmd_handler) {
            char* response_buffer = malloc(MAX_RESPONSE_PAYLOAD_SIZE);
            CHECK_RET_RETURN(!response_buffer, -1, "malloc fail");
            g_cmd_list[i].response = (void*)response_buffer;
            g_cmd_list[i].response_len = 0;
            int ret = g_cmd_list[i].cmd_handler(in_arg, arg_len, response_buffer, &g_cmd_list[i].response_len);
            if (ret != 0 && g_cmd_list[i].response) {
                free(g_cmd_list[i].response);
                g_cmd_list[i].response = NULL;
            }
        }
    }
    return 0;
}

int app_user_i2c_slave_oh1_process_rx_data(char* rx_data, int size)
{
    CHECK_RET_RETURN(!rx_data, -1, "!rx_data");
    CHECK_RET_RETURN(size <= 0, -1, "size %d invalid", size);

    int ret = -1;
    char* arg = NULL;
    int arg_len = 0;
    uint8_t reg_addr = rx_data[0];
    if (size != 1) {
        arg = rx_data + 1;
        arg_len = size -1;
    }
    ret = handle_rx_data(reg_addr, arg, arg_len);
    if (ret != 0) { return -1;}

    return 0;
}
