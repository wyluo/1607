#include <string.h>

#include "bwifi_interface.h"
#include "debug.h"
#include "queue_list.h"
#include "time_utils.h"
#include "websvr_monitor.h"
#include "websvr_monitor_priv.h"
#include "ble_wifi_info.h"
#include "net_utils.h"

typedef struct {
    char ssid[64];
    char pwd[64];
} wifi_info_t;

static wifi_info_t g_wifi_info = {
    .ssid = {0},
    .pwd = {0},
};
static buff_queue_t* queue_wifi_event = NULL;

static void bwifi_connect_callback(WIFI_USER_EVT_ID event_id, void* arg) {
    int bwifi_event_id = event_id;
    int ret = -1;
    dprt("event_id %d", bwifi_event_id);
    if (queue_wifi_event) {
        ret = buff_queue_push(queue_wifi_event, &bwifi_event_id, sizeof(bwifi_event_id));
        CHECK_RET_RETURN_NULL(ret != 0, "buff_queue_push error");
    }
}

int websvr_monitor_net_init(websvr_monitor_ctx_t* ctx) {
    CHECK_RET_RETURN(!ctx, -1, "!ctx");

    queue_wifi_event = buff_queue_open("queue_wifi_event");
    CHECK_RET_RETURN(!queue_wifi_event, -1, "buff_queue_open error");

    net_utils_set_reconnect_retries(0);

    get_ble_wifi_info_ssid_pwd(g_wifi_info.ssid, sizeof(g_wifi_info.ssid), NULL, g_wifi_info.pwd, sizeof(g_wifi_info.pwd), NULL);
    return 0;
}

void websvr_monitor_net_release(websvr_monitor_ctx_t* ctx) {
    CHECK_RET_RETURN_NULL(!ctx, "!ctx");

    if (queue_wifi_event) {
        buff_queue_close(queue_wifi_event);
        queue_wifi_event = NULL;
    }
}

void websvr_monitor_net(websvr_monitor_ctx_t* ctx, int check_rate_ms) {
    CHECK_RET_RETURN_NULL(!ctx, "!ctx");
    CHECK_RET_RETURN_NULL(check_rate_ms < 0, "check_rate_ms invalid");

    uint32_t now = time_utils_now_ms();
    if (ctx->monitor_net.last_check_time == 0) { ctx->monitor_net.last_check_time = now; }
    if (now - ctx->monitor_net.last_check_time < check_rate_ms) { return; }
    ctx->monitor_net.last_check_time = now;

    if (buff_queue_len(queue_wifi_event) > 0) {
        uint8_t* buf = NULL;
        uint32_t buf_len = 0;
        int ret = buff_queue_front_and_dequeue(queue_wifi_event, &buf, &buf_len);
        CHECK_RET_RETURN_NULL(ret != 0, "buff_queue_front_and_dequeue error");
        CHECK_RET_RETURN_NULL(!buf || buf_len != sizeof(int), "buff_queue_front_and_dequeue data error");
        int* bwifi_event_id = (int*)buf;
        if ((*bwifi_event_id) == WIFI_USER_EVT_GOT_IP) {
            if (ctx->cb) {
                ctx->cb(WM_EVENT_NET_CONNECTED, NULL, NULL, ctx->cb_param);
            }
        } else if ((*bwifi_event_id) == WIFI_USER_EVT_DISCONNECTED) {
            if (ctx->cb) {
                ctx->cb(WM_EVENT_NET_DISCONNECTED, NULL, NULL, ctx->cb_param);
            }
        }
        free(buf);
    }

    int bwifi_current_status = bwifi_get_current_status();
    if ((bwifi_current_status < BWIFI_STATUS_GOT_IP) && (strlen(g_wifi_info.ssid) > 0)) {
        dprt("try connect to %s", g_wifi_info.ssid);
        bwifi_reg_user_evt_handler(WIFI_USER_EVT_GOT_IP, bwifi_connect_callback);
        bwifi_reg_user_evt_handler(WIFI_USER_EVT_DISCONNECTED, bwifi_connect_callback);
        bwifi_connect_to_ssid(g_wifi_info.ssid, g_wifi_info.pwd, 0, 0, NULL);
    }

    char flash_ssid[64] = {0};
    char flash_pwd[64] = {0};
    get_ble_wifi_info_ssid_pwd(flash_ssid, sizeof(flash_ssid), NULL, flash_pwd, sizeof(flash_pwd), NULL);
    if (strcmp(g_wifi_info.ssid, flash_ssid) != 0 || strcmp(g_wifi_info.pwd, flash_pwd) != 0) {
        bwifi_disconnect();
        strncpy(g_wifi_info.ssid, flash_ssid, sizeof(g_wifi_info.ssid));
        strncpy(g_wifi_info.pwd, flash_pwd, sizeof(g_wifi_info.pwd));
    }
}
