#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "defs.h"
#include "shttpd.h"
#include "time_utils.h"
#include "websvr_api.h"
#include "websvr_wificonfig.h"
#ifdef XPLAY_WIFICONFIG_SUPPORT
#include "xplay_flash.h"
#include "string_utils.h"
#include "net_utils.h"
#include "wificonfig_xplay_html.h"
#else
#include "wificonfig_html.h"
#endif

typedef struct {
    uint32_t id;
    uint32_t content_length;
    uint32_t read_pos;
    void* base;
} session_t;

typedef struct {
#ifdef XPLAY_WIFICONFIG_SUPPORT
    char group_id[64];
    char channel[64];
#endif
    char conn_type[64];
    char ssid[32];
    char pwd[64];
} wificonfig_info_t;

static wificonfig_info_t wificonfig_info = {0};

#ifdef XPLAY_WIFICONFIG_SUPPORT
static int get_default_group_id() {
    int ret = -1;
    int group_id = -1;
    ret = xplay_flash_get_group_id(&group_id);
    if (ret != 0 || group_id < 0) {
        group_id = 0;
    }
    // dprt("origin group_id:%d", group_id);
    return group_id;
}
#endif

static int create_http_cmd_html(char* buffer, int buffer_len) {
    CHECK_RET_RETURN(!buffer, -1, "!buffer");
    CHECK_RET_RETURN(buffer_len <= 0, -1, "invalid buffer_len:%d", buffer_len);

#ifdef XPLAY_WIFICONFIG_SUPPORT
    int ret = -1;

    int group_id = get_default_group_id();
    CHECK_RET_RETURN(group_id < 0, -1, "get_default_group_id fail");

    char channel[16] = {0};
    xplay_flash_get_audio_channel_type(channel, sizeof(channel), NULL);
    // dprt("origin channel:%s", channel);

    uint8_t conn_type = XPLAY_FLASH_CONN_TYPE_COUNT;
    char ssid[64] = {0};
    char pwd[64] = {0};
    xplay_flash_get_wifi_ssid_pwd(&conn_type, ssid, sizeof(ssid), NULL, pwd, sizeof(pwd), NULL);
    char* conn_type_str = "";
    if (conn_type == XPLAY_FLASH_CONN_TYPE_AP) {
        conn_type_str = "ap";
    } else if (conn_type == XPLAY_FLASH_CONN_TYPE_P2P) {
        conn_type_str = "p2p";
        ret = sscanf(ssid, "DIRECT-%s", ssid);
        CHECK_RET_RETURN(ret != 1, -1, "sscanf fail");
    }
    // dprt("origin type:%s ssid:%s pwd:%s", conn_type_str, ssid, pwd);

    snprintf(buffer, buffer_len, HTTP_CMD_HTML, group_id, channel, conn_type_str, ssid, pwd);
#else
    snprintf(buffer, buffer_len, HTTP_CMD_HTML);
#endif
    return 0;
}

static void show_index(struct shttpd_arg* arg) {
    shttpd_printf(arg, "%s", "HTTP/1.1 200 OK\r\n");
    shttpd_printf(arg, "%s", "Content-Type: text/html\r\n\r\n");
    char html[4 * 1024] = {0};
    create_http_cmd_html(html, sizeof(html));
    shttpd_printf(arg, "%s", html);
    arg->flags |= SHTTPD_END_OF_OUTPUT;
}

static int get_content_length(struct shttpd_arg* arg) {
    const char* length = shttpd_get_header(arg, "Content-Length");
    CHECK_RET_RETURN(!length, -1, "shttpd_get_header");
    int ret = strtoul(length, NULL, 10);
    return ret;
}

static int check_is_error(shttp_arg_t* arg) {
    if ((arg->flags & SHTTPD_CONNECTION_ERROR) && arg->state) {
        free(arg->state);
        arg->state = NULL;
        eprt("check_is_error");
        return -1;
    }
    return 0;
}

static int check_header_is_ready(shttp_arg_t* arg) {
    session_t* sess = (session_t*)arg->state;
    int content_length = get_content_length(arg);
    if (content_length < 0) {
        shttpd_printf(arg, "HTTP/1.0 411 Length Required\n\n");
        arg->flags |= SHTTPD_END_OF_OUTPUT;
        return -1;
    }
    if (sess == NULL) {
        sess = (session_t*)malloc(sizeof(session_t));
        CHECK_RET_RETURN(!sess, -1, "malloc fails");
        memset(sess, 0, sizeof(session_t));
        sess->content_length = content_length;
        arg->state = sess;
        shttpd_printf(arg, "HTTP/1.0 200 OK\n");
        shttpd_printf(arg, "Content-Type: text/plain\r\n\r\n");
    }

    return 0;
}

static void split(char* src, const char* separator, char** dest, int* num) {
    CHECK_RET_RETURN_NULL(!src, "!src");
    CHECK_RET_RETURN_NULL(strlen(src) <= 0, "src empty");
    CHECK_RET_RETURN_NULL(!separator, "!separator");
    CHECK_RET_RETURN_NULL(strlen(separator) <= 0, "separator empty");
    CHECK_RET_RETURN_NULL(!dest, "!dest");
    CHECK_RET_RETURN_NULL(!num, "!num");

    char* pNext;
    int count = 0;
    pNext = strtok(src, separator);
    while (pNext != NULL) {
        *dest++ = pNext;
        ++count;
        pNext = strtok(NULL, separator);
    }
    *num = count;
}

static int proccess_post_data(char* buffer, uint32_t len) {
    CHECK_RET_RETURN(!buffer, -1, "!buffer");
    CHECK_RET_RETURN(len <= 0, -1, "len=%d,too short", len);

    char* item[8] = {0};
    int item_num = 0;
    split(buffer, "&", item, &item_num);
    memset(&wificonfig_info, 0, sizeof(wificonfig_info_t));
    int ret = -1;
    do {
        int i = 0;
        int err = -1;
#ifdef XPLAY_WIFICONFIG_SUPPORT
        err = sscanf(item[i], "group_id=%s", wificonfig_info.group_id);
        CHECK_RET_BREAK(err != 1, "sscanf fail");
        err = string_utils_is_digitstr(wificonfig_info.group_id);
        CHECK_RET_BREAK(err != 1, "input num group_id");
        i++;
        err = sscanf(item[i], "channel=%s", wificonfig_info.channel);
        CHECK_RET_BREAK(err != 1, "sscanf fail");
        i++;
#endif
        err = sscanf(item[i], "conn_type=%s", wificonfig_info.conn_type);
        CHECK_RET_BREAK(err != 1, "sscanf fail");
        i++;
        err = sscanf(item[i], "ssid=%s", wificonfig_info.ssid);
        CHECK_RET_BREAK(err != 1, "sscanf fail");
        i++;
        err = sscanf(item[i], "pwd=%s", wificonfig_info.pwd);
        CHECK_RET_BREAK(err != 1, "sscanf fail");
        i++;
        ret = 0;
    } while (0);
    if (ret != 0) { memset(&wificonfig_info, 0, sizeof(wificonfig_info_t)); }
    return ret;
}

static void process_form_post(shttp_arg_t* arg) {
    int ret = -1;
    ret = check_header_is_ready(arg);
    CHECK_RET_RETURN_NULL(ret < 0, "check_header_is_ready");
    ret = check_is_error(arg);
    CHECK_RET_RETURN_NULL(ret < 0, "check_is_error");
    session_t* sess = (session_t*)arg->state;
    if (!sess || sess->content_length <= 0) { return; }
    do {
        // user_data_callback(ctx, (void *)arg->in.buf, (void *)(&arg->in.len));
        char* buffer = arg->in.buf;
        uint32_t buffer_len = arg->in.len;
        dprt("%s", buffer);

        sess->read_pos += buffer_len;
        arg->in.num_bytes = buffer_len;

        ret = proccess_post_data(buffer, buffer_len);
        CHECK_RET_BREAK(ret != 0, "proccess_post_data fail");
#ifdef XPLAY_WIFICONFIG_SUPPORT
        dprt("group_id:%s", wificonfig_info.group_id);
        dprt("channel:%s", wificonfig_info.channel);
#endif
        dprt("conn_type:%s", wificonfig_info.conn_type);
        dprt("ssid:%s", wificonfig_info.ssid);
        dprt("pwd:%s", wificonfig_info.pwd);
    } while (0);
    if (sess->read_pos >= sess->content_length) {
        shttpd_printf(arg, "Success, Written %d bytes", sess->read_pos);
        free(sess);
        sess = NULL;
        arg->state = NULL;
        arg->flags |= SHTTPD_END_OF_OUTPUT;
    }
}

int websvr_register_wificonfig() {
    CHECK_RET_RETURN(!websvr_api_is_running(), -1, "!websvr_api_is_running()");
    do {
        int ret = -1;
        ret = websvr_api_register_uri("/form_post", &process_form_post, NULL);
        CHECK_RET_BREAK(ret < 0, "websvr_api_register_uri fail");
        ret = websvr_api_register_uri("*", &show_index, NULL);
        CHECK_RET_BREAK(ret < 0, "websvr_api_register_uri fail");
        memset(&wificonfig_info, 0, sizeof(wificonfig_info_t));
        return 0;
    } while(0);
    websvr_unregister_wificonfig();
    return -1;
}

int websvr_unregister_wificonfig() {
    //need unregister uri
    return 0;
}

int websvr_wificonfig_is_ready() {
    if (strlen(wificonfig_info.ssid) <= 0 || strlen(wificonfig_info.pwd) <= 0) { return 0; }
    return 1;
}

void* websvr_wificonfig_get_info() {
    if (websvr_wificonfig_is_ready()) {
        return &wificonfig_info;
    } else {
        return NULL;
    }
}

char* websvr_wificonfig_get_ssid(void* info_in) {
    CHECK_RET_RETURN(!info_in, NULL, "!info_in");
    char* result = NULL;
    wificonfig_info_t* info = (wificonfig_info_t*)info_in;
    if (info->ssid && strlen(info->ssid) > 0) {
        result = info->ssid;
    }
    return result;
}

char* websvr_wificonfig_get_pwd(void* info_in) {
    CHECK_RET_RETURN(!info_in, NULL, "!info_in");
    char* result = NULL;
    wificonfig_info_t* info = (wificonfig_info_t*)info_in;
    if (info->pwd && strlen(info->pwd) > 0) {
        result = info->pwd;
    }
    return result;
}

char* websvr_wificonfig_get_channel(void* info_in) {
    CHECK_RET_RETURN(!info_in, NULL, "!info_in");
    char* result = NULL;
#ifdef XPLAY_WIFICONFIG_SUPPORT
    wificonfig_info_t* info = (wificonfig_info_t*)info_in;
    if (info->channel && strlen(info->channel) > 0) {
        result = info->channel;
    }
#endif
    return result;
}

char* websvr_wificonfig_get_conn_type(void* info_in) {
    CHECK_RET_RETURN(!info_in, NULL, "!info_in");
    char* result = NULL;
    wificonfig_info_t* info = (wificonfig_info_t*)info_in;
    if (info->conn_type && strlen(info->conn_type) > 0) {
        result = info->conn_type;
    }
    return result;
}

char* websvr_wificonfig_get_group_id(void* info_in) {
    CHECK_RET_RETURN(!info_in, NULL, "!info_in");
    char* result = NULL;
#ifdef XPLAY_WIFICONFIG_SUPPORT
    wificonfig_info_t* info = (wificonfig_info_t*)info_in;
    if (info->group_id && strlen(info->group_id) > 0) {
        result = info->group_id;
    }
#endif
    return result;
}
