#include <stdint.h>
#include <string.h>

#include "app_user_uart_production_test.h"
#include "hal_trace.h"
#include "string_utils.h"
#include "uart_api.h"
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

#define UART_MAX_PAYLOAD_SIZE (1024)  // max payload size for transmit once.
#define UART_PARSE_MAX_ARGC   (12)    // parse the maximum number of string arguments

typedef void (*rx_cmd_handler_t)(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);

typedef struct {
    char* cmd_str;
    char* help_str;
    rx_cmd_handler_t cmd_handler;
} rx_cmd_t;

static void handle_cmd_get_bes_version(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);
static void handle_cmd_get_bes_sn(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);
static void handle_cmd_set_bes_sn(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);
static void handle_cmd_besphy(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);
static void handle_cmd_get_mac(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len);

static rx_cmd_t g_rx_cmd_list[] = {
    {"get_bes_version", "", handle_cmd_get_bes_version},
    {"get_bes_sn", "", handle_cmd_get_bes_sn},
    {"set_bes_sn", "", handle_cmd_set_bes_sn},
    {"besphy", "", handle_cmd_besphy},
    {"get_mac", "", handle_cmd_get_mac},
};

static int _set_wifi_addr(char addr[]) {
#ifdef FLASH_NV_FACTORY
    int ret = 0;
    struct wifi_factory_data data = {0};

    if (strlen(addr) == 17) {
        string_utils_str2mac(addr, data.wifi_addr);
    } else {
        eprt("input address format error");
        return -1;
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_ADDRESS, &data);
    if (!ret) {
        dprt("success:save address %02x:%02x:%02x:%02x:%02x:%02x, success",
             data.wifi_addr[0], data.wifi_addr[1], data.wifi_addr[2], data.wifi_addr[3], data.wifi_addr[4], data.wifi_addr[5]);
    } else {
        dprt("fail:save address failed!");
    }
    return 0;
#else
    return -1;
#endif
}

static int _get_wifi_addr(char* buff, uint32_t buff_len) {
    CHECK_RET_RETURN(!buff, -1, "!buff");
    CHECK_RET_RETURN(buff_len < 18, -1, "buff too small");

#ifdef FLASH_NV_FACTORY
    factory_section_wifi_t* wifi_data = factory_section_get_wifi_data();
    CHECK_RET_RETURN(!wifi_data, -1, "factory_section_get_wifi_data error");

    snprintf(buff, buff_len - 1, "%02X:%02X:%02X:%02X:%02X:%02X", wifi_data->data.mac_addr[0], wifi_data->data.mac_addr[1],
             wifi_data->data.mac_addr[2], wifi_data->data.mac_addr[3], wifi_data->data.mac_addr[4], wifi_data->data.mac_addr[5]);
    dprt("success:Get wifi addr: %s", buff);
    return 0;
#else
    return -1;
#endif
}

static void handle_cmd_get_bes_version(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len) {
    do {
        CHECK_RET_BREAK(in_argc < 1, "in_argc %d invalid", in_argc);
        CHECK_RET_BREAK(!in_argv, "!in_argv");
        CHECK_RET_BREAK(!out_response, "!out_response");
        CHECK_RET_BREAK(out_response_len <= 0, "out_response_len %d invalid", out_response_len);

        char software_version[32] = {0};
        int ret = xplay_get("software_version", (uint8_t*)software_version, sizeof(software_version), NULL);
        CHECK_RET_BREAK(ret != 0, "xplay_get error");

        snprintf(out_response, out_response_len - 1, "%s 0x%X %s", in_argv[0], strlen(software_version), software_version);
        return;
    } while (0);
    snprintf(out_response, out_response_len - 1, "%s 0x1 0x02", in_argv[0]);
}

static void handle_cmd_get_bes_sn(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len) {
    do {
        CHECK_RET_BREAK(in_argc < 1, "in_argc %d invalid", in_argc);
        CHECK_RET_BREAK(!in_argv, "!in_argv");
        CHECK_RET_BREAK(!out_response, "!out_response");
        CHECK_RET_BREAK(out_response_len <= 0, "out_response_len %d invalid", out_response_len);

        char sn[32] = {0};
        int ret = xplay_get("sn", (uint8_t*)sn, sizeof(sn), NULL);
        CHECK_RET_BREAK(ret != 0, "xplay_get error");

        snprintf(out_response, out_response_len - 1, "%s 0x%X %s", in_argv[0], strlen(sn), sn);
        return;
    } while (0);
    snprintf(out_response, out_response_len - 1, "%s 0x1 0x02", in_argv[0]);
}

static void handle_cmd_set_bes_sn(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len) {
    do {
        CHECK_RET_BREAK(in_argc < 2, "in_argc %d invalid", in_argc);
        CHECK_RET_BREAK(!in_argv, "!in_argv");
        CHECK_RET_BREAK(!out_response, "!out_response");
        CHECK_RET_BREAK(out_response_len <= 0, "out_response_len %d invalid", out_response_len);

        char* sn = in_argv[1];
        int ret = xplay_set("sn", sn, NULL, NULL);
        CHECK_RET_BREAK(ret != 0, "xplay_set error");

        snprintf(out_response, out_response_len - 1, "%s 0x1 0x01", in_argv[0]);
        return;
    } while (0);
    snprintf(out_response, out_response_len - 1, "%s 0x1 0x02", in_argv[0]);
}

static void handle_cmd_besphy(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len) {
    do {
        CHECK_RET_BREAK(in_argc < 2, "in_argc %d invalid", in_argc);
        CHECK_RET_BREAK(!in_argv, "!in_argv");
        CHECK_RET_BREAK(!out_response, "!out_response");
        CHECK_RET_BREAK(out_response_len <= 0, "out_response_len %d invalid", out_response_len);

        int ret = -1;
        char* sub_cmd = in_argv[1];
        if (strcmp(sub_cmd, "set_addr") == 0) {
            CHECK_RET_BREAK(in_argc < 3, "in_argc %d invalid", in_argc);
            char* addr = in_argv[2];
            ret = _set_wifi_addr(addr);
            CHECK_RET_BREAK(ret != 0, "_set_wifi_addr error");
        } else {
            dprt("unknown command!");
            break;
        }

        snprintf(out_response, out_response_len - 1, "%s 0x1 0x01", in_argv[0]);
        return;
    } while (0);
    snprintf(out_response, out_response_len - 1, "%s 0x1 0x02", in_argv[0]);
}

static void handle_cmd_get_mac(int in_argc, char* in_argv[], char* out_response, uint32_t out_response_len) {
    do {
        CHECK_RET_BREAK(in_argc < 2, "in_argc %d invalid", in_argc);
        CHECK_RET_BREAK(!in_argv, "!in_argv");
        CHECK_RET_BREAK(!out_response, "!out_response");
        CHECK_RET_BREAK(out_response_len <= 0, "out_response_len %d invalid", out_response_len);

        int ret = -1;
        char* sub_cmd = in_argv[1];
        if (strcmp(sub_cmd, "0") == 0) {
            char addr_str[24] = {0};
            ret = _get_wifi_addr(addr_str, sizeof(addr_str));
            CHECK_RET_BREAK(ret != 0, "_set_wifi_addr error");
            snprintf(out_response, out_response_len - 1, "%s 0x%X %s", in_argv[0], strlen(addr_str), addr_str);
        } else {
            dprt("unknown command!");
            break;
        }
        return;
    } while (0);
    snprintf(out_response, out_response_len - 1, "%s 0x1 0x02", in_argv[0]);
}

static int handle_rx_data(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc <= 0, -1, "argc %d invalid", argc);
    CHECK_RET_RETURN(!argv, -1, "!argv");

    char* cmd = argv[0];
    char response[UART_MAX_PAYLOAD_SIZE] = {0};
    int count = sizeof(g_rx_cmd_list) / sizeof(g_rx_cmd_list[0]);
    int is_found = 0;
    for (int i = 0; i < count; i++) {
        if ((strcmp(cmd, g_rx_cmd_list[i].cmd_str) == 0) && (g_rx_cmd_list[i].cmd_handler)) {
            g_rx_cmd_list[i].cmd_handler(argc, argv, response, sizeof(response));
            is_found = 1;
            break;
        }
    }
    if (strlen(response) > 0) {
        uart_tx(response, strlen(response));
    }
    if (!is_found) {
        return -1;
    }
    return 0;
}

int app_user_uart_production_test_process_rx_data(uint8_t* rx_data, int size) {
    CHECK_RET_RETURN(!rx_data, -1, "!rx_data");
    CHECK_RET_RETURN(size <= 0, -1, "size %d invalid", size);

    int ret = -1;
    char* argv[UART_PARSE_MAX_ARGC] = {0};
    int argv_used = 0;
    ret = string_utils_split((char*)rx_data, " ", argv, UART_PARSE_MAX_ARGC, &argv_used);
    CHECK_RET_RETURN(ret != 0, -1, "string_utils_split error");

    ret = handle_rx_data(argv_used, argv);
    if (ret != 0) {
        return -1;
    }

    return 0;
}
