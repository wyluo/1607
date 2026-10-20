/***************************************************************************
 *
 * Copyright 2015-2026 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <netdb.h>
#include "hal_timer.h"
#include "jansson.h"
#include "net_system.h"
#include "net_random.h"
#include "net_debug.h"
#include "bwifi_event.h"
#include "bwifi_lwip.h"
#include "bwifi_interface.h"
#include "wifi_nan_app.h"

#define WIFI_NAN_LOCAL_SERVER_DEFAULT_PORT_BASE (50200)
#define WIFI_NAN_LOCAL_CLIENT_DEFAULT_PORT_BASE (50600)
#define WIFI_NAN_RX_TASK_STACK_SIZE             (8 * 1024)
#define WIFI_NAN_TX_TASK_STACK_SIZE             (8 * 1024)
#define WIFI_NAN_TCP_TEST_TX_BURST_CNT          (5)

extern struct netif *p_netif_ap;

struct wifi_nan_link_info
{
    union
    {
        struct
        {
            bool ndp_id : 1;
            bool role : 1;
            bool protocol : 1;
            bool fd : 1;
            bool local_ndi : 1;
            bool local_ipv6 : 1;
            bool local_port : 1;
            bool peer_ndi : 1;
            bool peer_ipv6 : 1;
            bool peer_port : 1;
        } set;
        uint16_t setup;
    };

    int ndp_id;
    enum nan_link_role role;
    enum nan_protocol protocol;
    int fd;
    uint8_t local_ndi[ETH_ALEN];
    char local_ipv6[NAN_IPV6_SIZE];
    uint16_t local_port;
    uint8_t peer_ndi[ETH_ALEN];
    char peer_ipv6[NAN_IPV6_SIZE];
    uint16_t peer_port;
};

struct wifi_nan_recv_arg
{
    int fd;
    enum nan_protocol protocol;
    bool server;
};

struct wifi_nan_tx_test_arg
{
    int time;
    int fd;
    enum nan_protocol protocol;
    char local_ipv6[NAN_IPV6_SIZE];
    uint16_t local_port;
    char peer_ipv6[NAN_IPV6_SIZE];
    uint16_t peer_port;
};

static bool wifi_nan_rx_stat = true;
static bool wifi_nan_setup_l3_flag = false;
static enum nan_protocol wifi_nan_protocol_config = NAN_PROT_TCP;
static uint16_t wifi_nan_server_port = 0;
static struct wifi_nan_link_info wifi_nan_link_info;
static const char *wifi_nan_ios_app_key[] = {
    "startStreaming",
    "satelliteMovedTo",
    "testData",
    "doRateTest",
    "testString"
};
static osThreadId wifi_nan_recv_task_id = NULL;
static bool wifi_nan_recv_task_terminate = false;
static osThreadId wifi_nan_tx_test_task_id = NULL;
static bool wifi_nan_tx_test_running = false;
static bool wifi_nan_tx_test_task_terminate = false;

void wifi_nan_setup_l3(bool setup)
{
    wifi_nan_setup_l3_flag = setup;
}

bool wifi_nan_setup_l3_get(void)
{
    return wifi_nan_setup_l3_flag;
}

void wifi_nan_set_protocol(enum nan_protocol proto)
{
    wifi_nan_protocol_config = proto;
}

uint8_t wifi_nan_get_protocol(void)
{
    return (uint8_t)wifi_nan_protocol_config;
}

void wifi_nan_set_server_port(uint16_t port)
{
    wifi_nan_server_port = port;
}

uint16_t wifi_nan_get_server_port(void)
{
    return wifi_nan_server_port;
}

static inline void wifi_nan_link_reset(void)
{
    memset(&wifi_nan_link_info, 0, sizeof(struct wifi_nan_link_info));
}

static inline void wifi_nan_link_set_ndp_id(int ndp_id)
{
    wifi_nan_link_info.ndp_id = ndp_id;
    wifi_nan_link_info.set.ndp_id = true;
}

static inline void wifi_nan_link_set_role(enum nan_link_role role)
{
    wifi_nan_link_info.role = role;
    wifi_nan_link_info.set.role = true;
}

static inline void wifi_nan_link_set_protocol(enum nan_protocol protocol)
{
    wifi_nan_link_info.protocol = protocol;
    wifi_nan_link_info.set.protocol = true;
}

static inline void wifi_nan_link_set_fd(int fd)
{
    wifi_nan_link_info.fd = fd;
    wifi_nan_link_info.set.fd = true;
}

static inline void wifi_nan_link_set_local_ndi(const uint8_t *ndi)
{
    if (ndi) {
        memcpy(wifi_nan_link_info.local_ndi, ndi, ETH_ALEN);
        wifi_nan_link_info.set.local_ndi = true;
    }
}

static inline void wifi_nan_link_set_local_ipv6(const char *ipv6)
{
    if (ipv6) {
        memcpy(wifi_nan_link_info.local_ipv6, ipv6, NAN_IPV6_SIZE);
        wifi_nan_link_info.set.local_ipv6 = true;
    }
}

static inline void wifi_nan_link_set_local_port(uint16_t port)
{
    wifi_nan_link_info.local_port = port;
    wifi_nan_link_info.set.local_port = true;
}

static inline void wifi_nan_link_set_peer_ndi(const uint8_t *ndi)
{
    if (ndi) {
        memcpy(wifi_nan_link_info.peer_ndi, ndi, ETH_ALEN);
        wifi_nan_link_info.set.peer_ndi = true;
    }
}

static inline void wifi_nan_link_set_peer_ipv6(const char *ipv6)
{
    if (ipv6) {
        memcpy(wifi_nan_link_info.peer_ipv6, ipv6, NAN_IPV6_SIZE);
        wifi_nan_link_info.set.peer_ipv6 = true;
    }
}

static inline void wifi_nan_link_set_peer_port(uint16_t port)
{
    wifi_nan_link_info.peer_port = port;
    wifi_nan_link_info.set.peer_port = true;
}

static inline bool wifi_nan_link_is_setup(void)
{
    bool setup = wifi_nan_link_info.setup;
#if 0
    if (!setup) {
        TRACE(0, "%s not setup error", __func__);
    }
#endif
    return setup;
}

static inline int hwaddr_to_link_local_ip6addr(const uint8_t *hwaddr, ip6_addr_t *ip6addr)
{
    if (!hwaddr || !ip6addr)
        return -1;

    ip6addr->addr[0] = PP_HTONL(0xfe800000ul);
    ip6addr->addr[1] = 0;
    ip6addr->addr[2] = PP_HTONL((((uint32_t)(hwaddr[0] ^ 0x02)) << 24) |
                     ((uint32_t)(hwaddr[1]) << 16) |
                     ((uint32_t)(hwaddr[2]) << 8) |
                     (0xff));
    ip6addr->addr[3] = PP_HTONL((uint32_t)(0xfeul << 24) |
                     ((uint32_t)(hwaddr[3]) << 16) |
                     ((uint32_t)(hwaddr[4]) << 8) |
                     (hwaddr[5]));
    return 0;
}

static int hwaddr_to_link_local_ipv6_addr_str(const uint8_t *hwaddr, char *ipv6_str, int str_buf_size)
{
    ip6_addr_t ip6addr;

    if (!hwaddr || !ipv6_str) {
        TRACE(0, "%s arg NULL error", __func__);
        return -1;
    }

    memset(&ip6addr, 0, sizeof(ip6_addr_t));

    if (hwaddr_to_link_local_ip6addr(hwaddr, &ip6addr)) {
        TRACE(0, "%s hwaddr_to_link_local_ip6addr error", __func__);
        return -1;
    }

    if (!ip6addr_ntoa_r(&ip6addr, ipv6_str, str_buf_size)) {
        TRACE(0, "%s ip6addr_ntoa_r error", __func__);
        return -1;
    }

    return 0;
}

static inline uint16_t wifi_nan_get_le16(const uint8_t *a)
{
    return (a[1] << 8) | a[0];
}

static inline void wifi_nan_put_be64(uint8_t *a, u64 val)
{
    a[0] = val >> 56;
    a[1] = val >> 48;
    a[2] = val >> 40;
    a[3] = val >> 32;
    a[4] = val >> 24;
    a[5] = val >> 16;
    a[6] = val >> 8;
    a[7] = val & 0xff;
}

static inline u64 wifi_nan_get_be64(const uint8_t *a)
{
    return (((u64)a[0]) << 56) | (((u64)a[1]) << 48) |
        (((u64)a[2]) << 40) | (((u64)a[3]) << 32) |
        (((u64)a[4]) << 24) | (((u64)a[5]) << 16) |
        (((u64)a[6]) << 8) | ((u64)a[7]);
}

uint16_t wifi_nan_gen_server_port(void)
{
    static uint16_t wifi_nan_last_server_port = 0;
    uint8_t random;
    uint16_t port = 0;
    uint8_t max_retry = 16;
    while (max_retry--) {
        get_random_bytes(&random, 1);
        port = WIFI_NAN_LOCAL_SERVER_DEFAULT_PORT_BASE + random;
        if (port != wifi_nan_last_server_port) {
            wifi_nan_last_server_port = port;
            break;
        }
    }
    return port;
}

static uint16_t wifi_nan_gen_client_port(void)
{
    static uint16_t wifi_nan_last_client_port = 0;
    uint8_t random;
    uint16_t port = 0;
    uint8_t max_retry = 16;
    while (max_retry--) {
        get_random_bytes(&random, 1);
        port = WIFI_NAN_LOCAL_CLIENT_DEFAULT_PORT_BASE + random;
        if (port != wifi_nan_last_client_port) {
            wifi_nan_last_client_port = port;
            break;
        }
    }
    return port;
}

static int wifi_nan_add_neighbor(const uint8_t *hwaddr, struct netif *netif)
{
    ip6_addr_t ip6addr;

    if (!hwaddr)
        return -1;

    memset(&ip6addr, 0, sizeof(ip6_addr_t));

    hwaddr_to_link_local_ip6addr(hwaddr, &ip6addr);

    ip6_addr_assign_zone(&ip6addr, IP6_UNICAST, netif);

    if (ip6_static_neighbor_add(&ip6addr, hwaddr, ETH_ALEN, netif)) {
        TRACE(0, "%s ip6_static_neighbor_add error", __func__);
        return -1;
    }

    return 0;
}

static int wifi_nan_del_neighbor(const uint8_t *hwaddr, struct netif *netif)
{
    ip6_addr_t ip6addr;

    if (!hwaddr)
        return -1;

    memset(&ip6addr, 0, sizeof(ip6_addr_t));

    hwaddr_to_link_local_ip6addr(hwaddr, &ip6addr);

    ip6_addr_assign_zone(&ip6addr, IP6_UNICAST, netif);

    if (ip6_static_neighbor_remove(&ip6addr)) {
        TRACE(0, "%s ip6_static_neighbor_remove error", __func__);
        return -1;
    }

    return 0;
}

static char *wifi_nan_ios_app_data_build(const char *key, const char *value)
{
    if (!key)
        return NULL;

    char *json_str = NULL;
    json_t *root = json_object();
    json_t *data = json_object();

    if (value) {
        json_object_set_new(data, "str", json_string(value));
        json_object_set_new(root, key, data);
    } else {
        json_object_set_new(root, key, json_object());
    }
    json_str = json_dumps(root, JSON_COMPACT);
    // TRACE(0, "%s: [%s]", __func__, json_str);
    json_decref(data);
    json_decref(root);
    return json_str;
}

static uint32_t wifi_nan_ios_app_data_get_value_size(const char *key, uint32_t total_size)
{
    if (!key || !total_size) {
        return 0;
    }

    uint32_t used_size = strlen("str") + strlen(key) + 12;
    if (total_size <= used_size) {
        TRACE(0, "%s total_size %d, used %d", __func__, total_size, used_size);
        return 0;
    }

    return total_size - used_size + 1;
}

static bool wifi_nan_ios_app_data_parse(const char *json_str, const char *key, char **value)
{
    bool key_is_exist = false;
    char *vout = NULL;
    json_t *root;
    json_error_t error;

    if (value) {
        *value = NULL;
    }

    if (!json_str || !key)
        return key_is_exist;

    root = json_loads(json_str, 0, &error);
    if (!root) {
        TRACE(0, "%s json parse error %d", __func__, json_error_code(&error));
        // TRACE(0, "error str[%s]", error.text);
        return key_is_exist;
    }

    json_t *vobj = json_object_get(root, key);
    if (!vobj) {
        // TRACE(0, "key %s not exist", key);
        json_decref(root);
        return key_is_exist;
    }
    // TRACE(0, "key %s exist, type %d", key, json_typeof(vobj));

    key_is_exist = true;
    if (!json_is_string(vobj)) {
        json_decref(root);
        return key_is_exist;
    }

    const char *vstr = json_string_value(vobj);
    if (!vstr) {
        json_decref(root);
        return key_is_exist;
    }
    int vstr_len = strlen(vstr);
    TRACE(0, "%s key %s value %s(%d)", __func__, key, vstr, vstr_len);
    if (vstr_len) {
        vout = malloc(vstr_len);
        if (vout) {
            memcpy(vout, vstr, vstr_len);
            *value = vout;
        } else {
            TRACE(0, "%s alloc vout error", __func__);
        }
    }
    json_decref(root);
    return key_is_exist;
}

static int wifi_nan_ios_app_recv_parse(const char *recv, uint32_t length)
{
    if (!recv || !length)
        return -1;


    uint32_t json_len = (uint32_t)wifi_nan_get_be64((const uint8_t *)recv);
    if (json_len + 8 > length) {
        TRACE(0, "%s length error. json_len %d, length %d", __func__, json_len, length);
        return -1;
    }

    const char *json_str = recv + 8;

    char *json_value = NULL;
    bool parse_fail = true;
    for (size_t i = 0; i < ARRAY_SIZE(wifi_nan_ios_app_key); i++) {
        if (wifi_nan_ios_app_data_parse(json_str, wifi_nan_ios_app_key[i], &json_value)) {
            TRACE(0, "iOS msg [%s]:[%s]", wifi_nan_ios_app_key[i], json_value ? json_value : "json object");
            // NAN_TODO: user handler
            if (json_value) {
                free(json_value);
                json_value = NULL;
            }
            parse_fail = false;
            break;
        }
    }
    if (parse_fail) {
        TRACE(0, "%s msg parse fail", __func__);
    }

    return 0;
}

static void wifi_nan_recv_task(void const *arg)
{
    struct wifi_nan_recv_arg *recv_arg = (struct wifi_nan_recv_arg *)arg;
    int client_fd = -1, server_fd = -1, fd = -1;
    struct sockaddr_in6 client_addr, server_addr;
    socklen_t addr_len;
    int recv_size_max = 1024 * 8 - 1;
    int recv_len = -1;
    char *recv_buf = NULL;
    uint32_t start_tick = 0;
    uint32_t end_tick = 0;
    uint32_t cur_tick = 0;
    uint32_t rx_rate_kbps = 0;
    uint32_t bytes_recv_total = 0;
    uint32_t bytes_recv_total_10s = 0;
    uint32_t seqnum = 0;
    struct timeval tv;

    if (recv_arg->protocol == NAN_PROT_UNKNOWN) {
        TRACE(0, "%s unknown protocol error", __func__);
        goto exit;
    }

    recv_buf = malloc(recv_size_max + 1);
    if (!recv_buf) {
        TRACE(0, "%s recv_buf NULL error", __func__);
        goto exit;
    }

    if (recv_arg->server) {
        server_fd = recv_arg->fd;
        fd = server_fd;
        wifi_nan_link_reset();
        wifi_nan_link_set_role(NAN_LINK_SERVER);
        wifi_nan_link_set_protocol(recv_arg->protocol);
        TRACE(0, "%s server fd %d", __func__, fd);
    } else {
        client_fd = recv_arg->fd;
        fd = client_fd;
        TRACE(0, "%s client fd %d", __func__, fd);
    }

    if (recv_arg->server && recv_arg->protocol == NAN_PROT_TCP) {
        while (1) {
            tv.tv_sec = 1;
            tv.tv_usec = 0;
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            addr_len = sizeof(client_addr);
            client_fd = accept(fd, (struct sockaddr *)&client_addr, &addr_len);
            // TRACE(0, "%s accept %d", __func__, client_fd);
            if (client_fd < 0) {
                // NAN_TODO: continue or stop
                continue;
            } else {
                addr_len = sizeof(server_addr);
                getsockname(fd, (struct sockaddr *)&server_addr, &addr_len);
                wifi_nan_link_set_local_port(ntohs(server_addr.sin6_port));
                wifi_nan_link_set_peer_port(ntohs(client_addr.sin6_port));
                TRACE(0, "%s local_port %d, peer_port %d, client fd %d", __func__,
                    wifi_nan_link_info.local_port, wifi_nan_link_info.peer_port, client_fd);
                fd = client_fd;
                wifi_nan_link_set_fd(fd);
                break;
            }
        }
    }

    tv.tv_sec = 1;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    while (1) {
        if (recv_arg->protocol == NAN_PROT_UDP) {
            recv_len = recvfrom(fd, recv_buf, recv_size_max, 0, NULL, 0);
        }
        if (recv_arg->protocol == NAN_PROT_TCP) {
            recv_len = recv(fd, recv_buf, recv_size_max, 0);
        }
        if (recv_len < 0) {
            if (errno == EAGAIN) {
                if (wifi_nan_recv_task_terminate) {
                    TRACE(0, "%s terminate", __func__);
                    break;
                } else {
                    // TRACE(0, "%s EAGAIN", __func__);
                    continue;
                }
            } else if (errno == ENOTCONN) {
                TRACE(0, "%s ENOTCONN", __func__);
                break;
            } else {
                TRACE(0, "%s recv_len %d, errno %d", __func__, recv_len, errno);
                break;
            }
        } else if (recv_len != 0) {
            if (wifi_nan_rx_stat) {
                if (0 == start_tick) {
                    start_tick = hal_fast_sys_timer_get();
                    end_tick = start_tick + MS_TO_FAST_TICKS(1000);
                }
                cur_tick = hal_fast_sys_timer_get();
                bytes_recv_total += recv_len;
                if (cur_tick >= end_tick) {
                    rx_rate_kbps = bytes_recv_total * 8 / 1024;
                    TRACE(0, "\n\n[nan recv] %u.0 - %u.0 sec, recv %4d KBytes,Bandwidth %5u Kbits/sec\n",
                            seqnum, seqnum + 1, bytes_recv_total / 1024, rx_rate_kbps);
                    start_tick = 0;
                    seqnum++;
                    bytes_recv_total_10s += bytes_recv_total;
                    bytes_recv_total = 0;
                    if (seqnum % 10 == 0) {
                        rx_rate_kbps = bytes_recv_total_10s * 8 / 1024 / 10;
                        TRACE(0, "\n\nnan recv 10s stat: Recv %4d KBytes, Bandwidth %5u Kbits/sec\n",
                                bytes_recv_total_10s / 1024, rx_rate_kbps);
                        bytes_recv_total_10s = 0;
                    }
                }
            } else {
                recv_buf[recv_len] = 0;
                wifi_nan_ios_app_recv_parse(recv_buf, recv_len);
            }
        }
    }

exit:
    if (recv_buf) {
        free(recv_buf);
    }
    fd = recv_arg->fd;
    TRACE(0, "%s close_fd %d", __func__, fd);
    close(fd);
    free(recv_arg);
    wifi_nan_data_terminate();
    wifi_nan_recv_task_id = NULL;
    osThreadExit();
}
osThreadDef(wifi_nan_recv_task, osPriorityNormal, 1, WIFI_NAN_RX_TASK_STACK_SIZE, "wifi_nan_recv_task");

static void wifi_nan_tx_test_task(void const *arg)
{
    struct wifi_nan_tx_test_arg *tx_test_arg = NULL;
    const char *key = "doRateTest";
    const uint32_t mtu = 1500;
    uint32_t send_buf_size;
    uint32_t send_value_size;
    uint32_t send_json_len;
    uint32_t start_tick = 0;
    uint32_t end_tick = 0;
    uint32_t tmp_tick = 0;
    uint32_t tx_rate_kbps = 0;
    uint32_t seqnum = 0;
    uint32_t total_num = 0;
    uint32_t total_num_10s = 0;
    uint8_t *send_buf = NULL;
    uint8_t *send_json = NULL;
    uint8_t *send_value = NULL;
    // uint8_t tx_burst = WIFI_NAN_TCP_TEST_TX_BURST_CNT;
    struct sockaddr_in6 dst_addr;
    int fd = -1;

    tx_test_arg = (struct wifi_nan_tx_test_arg *)arg;
    if (!tx_test_arg) {
        TRACE(0, "%s arg NULL error", __func__);
        goto exit;
    }

    fd = tx_test_arg->fd;
    TRACE(0, "%s fd %d", __func__, fd);
    if (fd < 0) {
        TRACE(0, "%s fd %d error", __func__, fd);
        goto exit;
    }

    if (tx_test_arg->protocol == NAN_PROT_UNKNOWN) {
        TRACE(0, "%s protocol unknown error", __func__);
        goto exit;
    }

    send_buf_size = mtu - 40; // ipv6 header size
    if (tx_test_arg->protocol == NAN_PROT_TCP) {
        send_buf_size -= 20; // tcp header size
    }
    if (tx_test_arg->protocol == NAN_PROT_UDP) {
        send_buf_size -= 8; //udp header size
    }
    send_value_size = wifi_nan_ios_app_data_get_value_size(key, send_buf_size - 8);
    if (!send_value_size) {
        TRACE(0, "%s send_value 0 error", __func__);
        goto exit;
    }
    send_value = malloc(send_value_size);
    if (!send_value) {
        TRACE(0, "%s send_value NULL error", __func__);
        goto exit;
    }
    memset(send_value, 'A', send_value_size - 1);
    send_value[send_value_size - 1] = 0;

    send_json = (uint8_t *)wifi_nan_ios_app_data_build(key, (const char *)send_value);
    if (!send_json) {
        TRACE(0, "%s build json error", __func__);
        goto exit;
    }
    send_json_len = strlen((const char *)send_json);
    TRACE(0, "%s send_json_len %d, send_buf_size %d", __func__, send_json_len, send_buf_size);

    send_buf = malloc(send_buf_size);
    if (!send_buf) {
        TRACE(0, "%s send_buf NULL error", __func__);
        goto exit;
    }
    wifi_nan_put_be64(send_buf, send_json_len);
    memcpy(send_buf + 8, send_json, send_json_len);

    if (tx_test_arg->protocol == NAN_PROT_UDP) {
        memset(&dst_addr, 0, sizeof(struct sockaddr_in6));
        dst_addr.sin6_family = AF_INET6;
        inet6_aton(tx_test_arg->peer_ipv6, &dst_addr.sin6_addr);
        dst_addr.sin6_port = htons(tx_test_arg->peer_port);
    }

    while (1) {
        if (wifi_nan_tx_test_task_terminate) {
            TRACE(0, "%s terminate", __func__);
            break;
        }
        if (!wifi_nan_tx_test_running) {
            start_tick = 0;
            total_num = 0;
            seqnum = 0;
            osDelay(5);
            continue;
        }
        if (0 == start_tick) {
            start_tick = hal_fast_sys_timer_get();
            end_tick = start_tick + MS_TO_FAST_TICKS(1000);
        }

        tmp_tick = hal_fast_sys_timer_get();
        if (tmp_tick < end_tick) {
            total_num++;
        } else {
            tx_rate_kbps = total_num * send_buf_size * 8 / 1024;
            TRACE(0, "\n\n[nan send] : %u.0 - %u.0 sec,Transfer %4d KBytes,Bandwidth %5u Kbits/sec\n",
                        seqnum, seqnum + 1, total_num * send_buf_size / 1024, tx_rate_kbps);
            start_tick = 0;
            seqnum++;
            total_num_10s += total_num;
            total_num = 1;
            if (seqnum % 10 == 0) {
                tx_rate_kbps = total_num_10s * send_buf_size * 8 / 1024 / 10;
                TRACE(0, "\n\n[nan send] 10s stat: Transfer %4d KBytes, Bandwidth %5u Kbits/sec\n",
                        total_num_10s * send_buf_size / 1024, tx_rate_kbps);
                total_num_10s = 0;
            }
        }

        if (tx_test_arg->protocol == NAN_PROT_TCP) {
            if (send(fd, send_buf, send_buf_size, 0) < 0) {
                TRACE(0, "%s send fail", __func__);
                break;
            }
        }
        if (tx_test_arg->protocol == NAN_PROT_UDP) {
            if (sendto(fd, send_buf, send_buf_size, 0, (struct sockaddr *)&dst_addr, sizeof(dst_addr)) < 0) {
                TRACE(0, "%s sendto fail", __func__);
                break;
            }
        }
        // TRACE(0, "%s send %d done", __func__, send_buf_size);
#if 0
        if (tx_test_arg->protocol == NAN_PROT_TCP) {
            if (--tx_burst == 0) {
                osDelay(1);
                tx_burst = WIFI_NAN_TCP_TEST_TX_BURST_CNT;
            }
        } else {
            osDelay(1);
        }
#endif

#if 0
        if (FAST_TICKS_TO_MS(hal_fast_sys_timer_get()) - timestamp > timer)
            break;
#endif

    }

exit:
    // close(fd) is called by recv thread.
    if (send_value) {
        free(send_value);
    }
    if (send_json) {
        free(send_json);
    }
    if (send_buf) {
        free(send_buf);
    }
    if (tx_test_arg) {
        free(tx_test_arg);
    }
    wifi_nan_data_terminate();
    wifi_nan_tx_test_task_id = NULL;
    osThreadExit();
}
osThreadDef(wifi_nan_tx_test_task, osPriorityNormal, 1, WIFI_NAN_TX_TASK_STACK_SIZE, "wifi_nan_tx_test");

static int wifi_nan_data_confirm_evt_process(BWIFI_EVENT_NAN_DATA_CONFIRM_T *param)
{
    TRACE(0, "%s role %d, ndp_id %d, peer_ndi " MACSTR " port %d, protocol %d", __func__, param->local_role, param->ndp_id, MAC2STR(param->peer_ndi), param->peer_port, param->peer_protocol);

    if (param->local_role == 0) {
        bwifi_nan_sub_stop();
    }
    if (param->local_role == 1) {
        bwifi_nan_pub_stop();
    }

    if (!wifi_nan_setup_l3_get()) {
        TRACE(0, "%s not need setup L3", __func__);
        if (param->local_role == 0) {
            TRACE(0, "%s terminate peer", __func__);
        }
        return -1;
    }

    if (!p_netif_ap) {
        TRACE(0, "%s netif NULL error", __func__);
        return -1;
    }
    bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_UP);
    if (wifi_nan_add_neighbor(param->peer_ndi, p_netif_ap)) {
        TRACE(0, "%s add neighbor error", __func__);
        return -1;
    }

    uint16_t local_port = 0, peer_port = 0;
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;
    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    if (param->local_role == 0) {
        // local as initiator and client
        // get peer port from ssi
        local_port = wifi_nan_gen_client_port();
        peer_port = param->peer_port;
        if (peer_port == 0) {
            TRACE(0, "%s can not get peer server port, terminate datapath", __func__);
            bwifi_nan_datapath_end(param->local_ndi, 0, param->ndp_id);
            return -1;
        }

        bwifi_sys_event.event_id = EVENT_NAN_EVENT;
        bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_CLIENT_START;

        bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.ndp_id = param->ndp_id;
        if (wifi_nan_protocol_config == NAN_PROT_TCP) {
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.protocol = NAN_PROT_TCP;
        } else {
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.protocol = NAN_PROT_UDP;
        }
        TRACE(0, "%s protocol %d", __func__,
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.protocol);
        memcpy(bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.local_ndi, param->local_ndi, ETH_ALEN);
        memcpy(bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.peer_ndi, param->peer_ndi, ETH_ALEN);
        bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.local_port = local_port;
        bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.peer_port = peer_port;
        hwaddr_to_link_local_ipv6_addr_str(param->local_ndi,
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.local_ipv6, NAN_IPV6_SIZE);
        TRACE(0, "%s local as client ipv6 %s port %d", __func__,
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.local_ipv6, local_port);
        hwaddr_to_link_local_ipv6_addr_str(param->peer_ndi,
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.peer_ipv6, NAN_IPV6_SIZE);
        TRACE(0, "%s peer as server ipv6 %s port %d", __func__,
            bwifi_sys_event.event_info.nan_event.nan_evt_info.client_start.peer_ipv6, peer_port);

        if (bwifi_send_event(&bwifi_sys_event)) {
            TRACE(0, "%s send EVENT_NAN_CLIENT_START error", __func__);
            return -1;
        }
    } else {
        // local as responder and server
        char ipv6[NAN_IPV6_SIZE];
        wifi_nan_link_set_ndp_id(param->ndp_id);
        wifi_nan_link_set_local_ndi(param->local_ndi);
        memset(ipv6, 0, NAN_IPV6_SIZE);
        hwaddr_to_link_local_ipv6_addr_str(param->local_ndi, ipv6, NAN_IPV6_SIZE);
        wifi_nan_link_set_local_ipv6(ipv6);
        wifi_nan_link_set_peer_ndi(param->peer_ndi);
        memset(ipv6, 0, NAN_IPV6_SIZE);
        hwaddr_to_link_local_ipv6_addr_str(param->peer_ndi, ipv6, NAN_IPV6_SIZE);
        wifi_nan_link_set_peer_ipv6(ipv6);
    }

    return 0;
}

static int wifi_nan_server_start_process(BWIFI_EVENT_NAN_SERVER_START_T *param)
{
    struct wifi_nan_recv_arg *recv_arg;
    int fd = -1;
    struct sockaddr_in6 addr;
    int port;
    uint8_t local_ndi[ETH_ALEN];
    char ipv6_str[NAN_IPV6_SIZE];

    if (param->protocol == NAN_PROT_UNKNOWN) {
        TRACE(0, "%s protocol unkwnow", __func__);
        return -1;
    }

    if (wifi_nan_recv_task_id) {
        TRACE(0, "%s nan client task already create", __func__);
        return -1;
    }

    port = wifi_nan_gen_server_port();
    wifi_nan_set_server_port(port);

    if (bwifi_nan_get_local_nmi(local_ndi)) {
        TRACE(0, "%s get local nmi error", __func__);
        return -1;
    }
    hwaddr_to_link_local_ipv6_addr_str(local_ndi, ipv6_str, NAN_IPV6_SIZE);

    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(port);
    addr.sin6_addr = in6addr_any;

    if (param->protocol == NAN_PROT_TCP) {
        fd = socket(AF_INET6, SOCK_STREAM, 0);
        if (fd < 0) {
            TRACE(0, "%s tcp socket error fd %d", __func__, fd);
            return -1;
        }

        if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
            TRACE(0, "%s tcp bind error", __func__);
            close(fd);
            return -1;
        }

        if (listen(fd, 128) < 0) {
            TRACE(0, "%s tcp listen error", __func__);
            close(fd);
            return -1;
        }
    }

    if (param->protocol == NAN_PROT_UDP) {
        fd = socket(AF_INET6, SOCK_DGRAM, 0);
        if (fd < 0) {
            TRACE(0, "%s udp socket error fd %d", __func__, fd);
            return -1;
        }

        if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
            TRACE(0, "%s udp bind error", __func__);
            close(fd);
            return -1;
        }
    }

    TRACE(0, "%s fd %d", __func__, fd);

    recv_arg = malloc(sizeof(struct wifi_nan_recv_arg));
    if (!recv_arg) {
        TRACE(0, "%s recv_arg alloc error", __func__);
        close(fd);
        return -1;
    }
    recv_arg->fd = fd;
    recv_arg->protocol = param->protocol;
    recv_arg->server = true;
    wifi_nan_recv_task_terminate = false;
    wifi_nan_recv_task_id = osThreadCreate(osThread(wifi_nan_recv_task), recv_arg);
    if (wifi_nan_recv_task_id == NULL) {
        TRACE(0, "%s udp client thread create error", __func__);
        free(recv_arg);
        return -1;
    }

    return 0;
}

static int wifi_nan_server_stop_process(BWIFI_EVENT_NAN_SERVER_STOP_T *param)
{
    TRACE(0, "%s", __func__);
    return 0;
}

extern struct netif *p_netif_ap;
static int wifi_nan_client_start_process(BWIFI_EVENT_NAN_CLIENT_START_T *param)
{
    TRACE(0, "%s", __func__);

    int fd = -1;
    struct sockaddr_in6 peer_addr, local_addr;
    struct wifi_nan_recv_arg *recv_arg;

    if (param->protocol == NAN_PROT_UNKNOWN) {
        TRACE(0, "%s protocol unkwnow", __func__);
        return -1;
    }

    if (wifi_nan_recv_task_id) {
        TRACE(0, "%s nan client task already create", __func__);
        return -1;
    }

    memset(&peer_addr, 0, sizeof(struct sockaddr_in6));
    peer_addr.sin6_family = AF_INET6;
    inet6_aton(param->peer_ipv6, &peer_addr.sin6_addr);
    peer_addr.sin6_port = htons(param->peer_port);

    memset(&local_addr, 0, sizeof(struct sockaddr_in6));
    local_addr.sin6_family = AF_INET6;
    inet6_aton(param->local_ipv6, &local_addr.sin6_addr);
    local_addr.sin6_port = htons(param->local_port);
    TRACE(0, "%s netif_ap num %d", __func__, p_netif_ap->num);

    if (param->protocol == NAN_PROT_UDP) {
        fd = socket(AF_INET6, SOCK_DGRAM, 0);
        if (fd < 0) {
            TRACE(0, "%s udp socket error fd %d", __func__, fd);
            return -1;
        }
        TRACE(0, "%s fd %d", __func__, fd);
        if (bind(fd, (struct sockaddr *)&local_addr, sizeof(local_addr))) {
            TRACE(0, "%s bind local addr error", __func__);
            close(fd);
            return -1;
        }
    }
    if (param->protocol == NAN_PROT_TCP) {
        fd = socket(AF_INET6, SOCK_STREAM, 0);
        if (fd < 0) {
            TRACE(0, "%s tcp socket error fd %d", __func__, fd);
            return -1;
        }
        TRACE(0, "%s fd %d", __func__, fd);
        if (bind(fd, (struct sockaddr *)&local_addr, sizeof(local_addr))) {
            TRACE(0, "%s bind local addr error", __func__);
            close(fd);
            return -1;
        }
        TRACE(0, "%s tcp connect start", __func__);
        if (connect(fd, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) != 0) {
            TRACE(0, "%s connect peer addr error", __func__);
            close(fd);
            return -1;
        }
        TRACE(0, "%s tcp connect end", __func__);
        TRACE(0, "\n\n[NAN_SUCC] Datapath Setup\n");
    }

    recv_arg = malloc(sizeof(struct wifi_nan_recv_arg));
    if (!recv_arg) {
        TRACE(0, "%s recv_arg alloc error", __func__);
        close(fd);
        return -1;
    }
    recv_arg->fd = fd;
    recv_arg->protocol = param->protocol;
    recv_arg->server = false;
    wifi_nan_recv_task_terminate = false;
    wifi_nan_recv_task_id = osThreadCreate(osThread(wifi_nan_recv_task), recv_arg);
    if (wifi_nan_recv_task_id == NULL) {
        TRACE(0, "%s udp client thread create error", __func__);
        free(recv_arg);
        return -1;
    }
    // Sent data for iOS start trigger.
    uint8_t *ios_test_send_buf = NULL;
    char *ios_test_content = NULL;
    int ios_test_content_len;
    int ios_test_send_size;
    int send_ret;
    uint8_t ios_test_send_count;

    do {
        ios_test_content = wifi_nan_ios_app_data_build("startStreaming", NULL);
        if (!ios_test_content) {
            TRACE(0, "%s build ios app data error", __func__);
            break;
        }
        ios_test_content_len = strlen(ios_test_content);
        ios_test_send_size = ios_test_content_len + 8;
        ios_test_send_buf = malloc(ios_test_send_size);
        if (!ios_test_send_buf) {
            TRACE(0, "%s build ios test send buf error", __func__);
            free(ios_test_content);
            break;
        }
        wifi_nan_put_be64(ios_test_send_buf, (u64)ios_test_content_len);
        memcpy(ios_test_send_buf + 8, ios_test_content, ios_test_content_len);
        free(ios_test_content);

        send_ret = -1;
        ios_test_send_count = 10;
        while (ios_test_send_count--) {
            if (param->protocol == NAN_PROT_UDP) {
                send_ret = sendto(fd, ios_test_send_buf, ios_test_send_size, 0, (struct sockaddr *)&peer_addr, sizeof(peer_addr));
            }
            if (param->protocol == NAN_PROT_TCP) {
                send_ret = send(fd, ios_test_send_buf, ios_test_send_size, 0);
            }
            if (send_ret == -1) {
                TRACE(0, "%s send error", __func__);
                TRACE(0, "%s close_fd %d", __func__, fd);
                close(fd);
                break;
            }
        }
        free(ios_test_send_buf);

        wifi_nan_link_reset();
        wifi_nan_link_set_ndp_id(param->ndp_id);
        wifi_nan_link_set_protocol(param->protocol);
        wifi_nan_link_set_fd(fd);
        wifi_nan_link_set_local_ndi(param->local_ndi);
        wifi_nan_link_set_local_ipv6(param->local_ipv6);
        wifi_nan_link_set_local_port(param->local_port);
        wifi_nan_link_set_peer_ndi(param->peer_ndi);
        wifi_nan_link_set_peer_ipv6(param->peer_ipv6);
        wifi_nan_link_set_peer_port(param->peer_port);
        wifi_nan_link_set_role(NAN_LINK_CLIENT);
    } while (0);

    return 0;
}

static int wifi_nan_client_stop_process(BWIFI_EVENT_NAN_CLIENT_STOP_T *param)
{
    TRACE(0, "%s fd %d", __func__, param->fd);
#if 0
    wifi_nan_tx_test_task_terminate = true;
    wifi_nan_recv_task_terminate = true;
#endif
    return 0;
}

static int wifi_nan_tx_test_process(BWIFI_EVENT_NAN_TX_TEST_T *param)
{
    BWIFI_EVENT_NAN_TX_TEST_T *tx_test_param = (BWIFI_EVENT_NAN_TX_TEST_T *)param;
    if (tx_test_param->action == 0) {
        if (!wifi_nan_tx_test_task_id) {
            TRACE(0, "%s nan tx test task not setup", __func__);
            return -1;
        }
        TRACE(0, "%s nan_tx test stop", __func__);
        wifi_nan_tx_test_running = false;
    } else {
        // start tx test
        if (wifi_nan_tx_test_task_id) {
            TRACE(0, "%s nan tx test task already setup, tx test continue", __func__);
            wifi_nan_tx_test_running = true;
        } else {
            if (!wifi_nan_link_is_setup()) {
                TRACE(0, "%s nan link not setup error", __func__);
                return -1;
            }
            struct wifi_nan_tx_test_arg *tx_test_arg = malloc(sizeof(struct wifi_nan_tx_test_arg));
            if (!tx_test_arg) {
                TRACE(0, "%s tx_test_arg alloc error", __func__);
                return -1;
            }
            tx_test_arg->time = tx_test_param->time;
            tx_test_arg->fd = wifi_nan_link_info.fd;
            tx_test_arg->protocol = wifi_nan_link_info.protocol;
            memcpy(tx_test_arg->local_ipv6, wifi_nan_link_info.local_ipv6, NAN_IPV6_SIZE);
            memcpy(tx_test_arg->peer_ipv6, wifi_nan_link_info.peer_ipv6, NAN_IPV6_SIZE);
            tx_test_arg->local_port = wifi_nan_link_info.local_port;
            tx_test_arg->peer_port = wifi_nan_link_info.peer_port;
            wifi_nan_tx_test_running = true;
            wifi_nan_tx_test_task_terminate = false;
            wifi_nan_tx_test_task_id = osThreadCreate(osThread(wifi_nan_tx_test_task), tx_test_arg);
            if (wifi_nan_tx_test_task_id == NULL) {
                TRACE(0, "%s nan tx test thread create error", __func__);
                free(tx_test_arg);
                return -1;
            }
        }
    }

    return 0;
}

static int wifi_nan_rx_test_process(BWIFI_EVENT_NAN_RX_TEST_T *param)
{
    if (!wifi_nan_link_is_setup()) {
        TRACE(0, "%s nan link not setup error", __func__);
        return -1;
    }

    // notify the server recv thread to statistic the recv data.

    return 0;
}

int wifi_nan_data_terminate(void)
{
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;
    uint8_t *initiator_ndi = NULL;

    bwifi_nan_sub_stop();
    bwifi_nan_pub_stop();

    if (!wifi_nan_link_is_setup()) {
        TRACE(0, "%s nan link not setup", __func__);
        return -1;
    }

    if (wifi_nan_link_info.role == NAN_LINK_CLIENT) {
        initiator_ndi = wifi_nan_link_info.local_ndi;
    } else if (wifi_nan_link_info.role == NAN_LINK_SERVER) {
        initiator_ndi = wifi_nan_link_info.peer_ndi;
    } else {
        TRACE(0, "%s role %d error", __func__, wifi_nan_link_info.role);
        return -1;
    }

    wifi_nan_del_neighbor(wifi_nan_link_info.peer_ndi, p_netif_ap);
    bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_DOWN);

    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    bwifi_sys_event.event_id = EVENT_NAN_EVENT;
    bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_DATA_TERMINATE;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.data_terminate.role = wifi_nan_link_info.role;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.data_terminate.ndp_id = wifi_nan_link_info.ndp_id;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.data_terminate.reason = 0;
    memcpy(bwifi_sys_event.event_info.nan_event.nan_evt_info.data_terminate.initiator_ndi, initiator_ndi, ETH_ALEN);
    if (bwifi_send_event(&bwifi_sys_event)) {
        TRACE(0, "%s send EVENT_NAN_DATA_TERMINATE error", __func__);
        return -1;
    }
    memset(&wifi_nan_link_info, 0, sizeof(wifi_nan_link_info));
    return 0;
}

static int wifi_nan_data_terminate_event_process(BWIFI_EVENT_NAN_DATA_TERMINATE_T *param)
{
    if (!param) {
        TRACE(0, "%s param NULL error", __func__);
        return -1;
    }

    wifi_nan_tx_test_task_terminate = true;
    if (param->role == NAN_LINK_CLIENT) {
        wifi_nan_recv_task_terminate = true;
    }
    if (param->role == NAN_LINK_SERVER) {
    }

#if 1
    TRACE(0, "%s wait task terminate start", __func__);
    uint8_t wait_count = 200;
    while (wait_count) {
        if (wifi_nan_tx_test_task_terminate) {
            if (wifi_nan_tx_test_task_id) {
                osDelay(10);
                wait_count--;
            } else {
                TRACE(0, "%s tx_test_task terminate", __func__);
                break;
            }
        } else {
            break;
        }
        if (wait_count % 10 == 0) {
            TRACE(0, "%s wait tx task terminate ...", __func__);
        }
    }
    wait_count = 200;
    while (wait_count) {
        if (wifi_nan_recv_task_terminate) {
            if (wifi_nan_recv_task_id) {
                osDelay(10);
                wait_count--;
            } else {
                TRACE(0, "%s client_recv_task terminate", __func__);
                break;
            }
        } else {
            break;
        }
        if (wait_count % 10 == 0) {
            TRACE(0, "%s wait rx task terminate ...", __func__);
        }
    }
    TRACE(0, "%s wait task terminate end", __func__);
#endif

    if (bwifi_nan_datapath_end(param->initiator_ndi, param->reason, param->ndp_id)) {
        TRACE(0, "%s bwifi_nan_datapath_end error", __func__);
        return -1;
    }

    return 0;
}

int wifi_nan_event_process(BWIFI_NAN_EVENT_ID evt_id, BWIFI_NAN_EVENT_INFO_U *evt_info)
{
    TRACE(0, "%s evt_id %d", __func__, evt_id);

    switch (evt_id) {
        case EVENT_NAN_DATA_CONFIRM:
            wifi_nan_data_confirm_evt_process(&evt_info->data_confirm);
            break;
        case EVENT_NAN_DATA_TERMINATE:
            wifi_nan_data_terminate_event_process(&evt_info->data_terminate);
            break;
        case EVENT_NAN_SERVER_START:
            wifi_nan_server_start_process(&evt_info->server_start);
            break;
        case EVENT_NAN_SERVER_STOP:
            wifi_nan_server_stop_process(&evt_info->server_stop);
            break;
        case EVENT_NAN_CLIENT_START:
            wifi_nan_client_start_process(&evt_info->client_start);
            break;
        case EVENT_NAN_CLIENT_STOP:
            wifi_nan_client_stop_process(&evt_info->client_stop);
            break;
        case EVENT_NAN_TX_TEST:
            wifi_nan_tx_test_process(&evt_info->tx_test);
            break;
        case EVENT_NAN_RX_TEST:
            wifi_nan_rx_test_process(&evt_info->rx_test);
            break;
        default:
            TRACE(0, "%s unsupport evt_id %d", __func__, evt_id);
            break;
    }

    return 0;
}

int wifi_nan_client_stop(void)
{
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;

    if (!wifi_nan_link_is_setup()) {
        TRACE(0, "%s nan link not setup error", __func__);
        return -1;
    }

    if (wifi_nan_link_info.role != NAN_LINK_CLIENT) {
        TRACE(0, "%s no client link", __func__);
        return -1;
    }

    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    bwifi_sys_event.event_id = EVENT_NAN_EVENT;
    bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_CLIENT_STOP;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.client_stop.fd = wifi_nan_link_info.fd;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.client_stop.recv_thread_id = wifi_nan_recv_task_id;
    bwifi_send_event(&bwifi_sys_event);
    return 0;
}

int wifi_nan_server_start(void)
{
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;

    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    bwifi_sys_event.event_id = EVENT_NAN_EVENT;
    bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_SERVER_START;
    if (wifi_nan_protocol_config == NAN_PROT_TCP) {
        bwifi_sys_event.event_info.nan_event.nan_evt_info.server_start.protocol = NAN_PROT_TCP;
    } else {
        bwifi_sys_event.event_info.nan_event.nan_evt_info.server_start.protocol = NAN_PROT_UDP;
    }
    // char local_ipv6[NAN_IPV6_SIZE];
    // uint16_t local_port;
    bwifi_send_event(&bwifi_sys_event);
    wifi_nan_setup_l3(true);
    return 0;
}

int wifi_nan_tx_test(int time_s, int action)
{
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;
    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    bwifi_sys_event.event_id = EVENT_NAN_EVENT;
    bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_TX_TEST;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.tx_test.time = time_s;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.tx_test.action = action;
    bwifi_send_event(&bwifi_sys_event);
    return 0;
}

int wifi_nan_rx_test(int time_s)
{
    BWIFI_SYSTEM_EVENT_T bwifi_sys_event;
    memset(&bwifi_sys_event, 0, sizeof(BWIFI_SYSTEM_EVENT_T));
    bwifi_sys_event.event_id = EVENT_NAN_EVENT;
    bwifi_sys_event.event_info.nan_event.nan_evt_id = EVENT_NAN_RX_TEST;
    bwifi_sys_event.event_info.nan_event.nan_evt_info.rx_test.time = time_s;
    bwifi_send_event(&bwifi_sys_event);
    return 0;
}
