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
#include "cmsis_os2.h"
#include "net_list.h"
#include "bwifi_lwip.h"
#include "jansson.h"
#include "nan_ios_app.h"
#include "hal_timer.h"

#define SOCKET_IPV6_MAX_FDS                 (12)
#define IP6_ADDR_CP_SIZE_MAX                (128) // IPv6 address in ascii representation (e.g. "FF01::1")
#define SESSION_RECV_BUF_SIZE_MAX           (1024 * 4)
#define NAN_IOS_TCP_TEST_TX_BURST_CNT       (5)

typedef void (*socket_readable_cb_t)(int fd, void *arg);

typedef struct
{
    int fd;
    socket_readable_cb_t cb;
    void *arg;
    bool in_use;
} fd_entry_t;

struct nan_ios_app
{
    bool inited;
    enum nan_ios_role role;
    enum nan_ios_protocol protocol;
    struct nan_ios_evt evt;
    bool netif_link_up;
    struct dlist sessions;
    fd_entry_t fd_table[SOCKET_IPV6_MAX_FDS];
    osMutexId_t fd_mutex;
    osThreadId_t recv_thread;
    bool recv_running;
};

struct nan_ios_session
{
    struct dlist list;
    enum nan_ios_role local_role;
    enum nan_ios_protocol protocol;
    uint8_t local_ndi[ETH_ALEN];
    uint8_t peer_nmi[ETH_ALEN];
    uint8_t peer_ndi[ETH_ALEN];
    char local_ip6addr_cp[IP6_ADDR_CP_SIZE_MAX];
    char peer_ip6addr_cp[IP6_ADDR_CP_SIZE_MAX];
    uint16_t local_port;
    uint16_t peer_port;
    int fd;        /* data socket: connected socket for client/udp, accepted socket for tcp server */
    int listen_fd; /* TCP server only: listen socket returned by listen() */
    uint8_t recv_buf[SESSION_RECV_BUF_SIZE_MAX];
    bool throughput_test;
    /* RX throughput statistics */
    uint32_t rx_start_tick;
    uint32_t rx_end_tick;
    uint32_t rx_bytes_total;
    uint32_t rx_bytes_total_10s;
    uint32_t rx_seqnum;
    uint32_t rx_rate_kbps;
    /* TX throughput test control */
    osThreadId_t tx_thread;
    bool tx_running;
    bool tx_terminate;
    bool tx_pending; /* TCP server: TX requested before accept(), defer start */
};

static struct nan_ios_app nan_app_data = { 0 };

static struct netif *p_netif_ap = NULL;

static const osMutexAttr_t nan_ios_fd_mutex_attr = {
    .name = "sock_fd_mtx",
    .attr_bits = osMutexPrioInherit,
    .cb_mem = NULL,
    .cb_size = 0,
};

static const osThreadAttr_t nan_ios_recv_thread_attr = {
    .name = "sock_recv",
    .stack_size = 4096,
    .priority = osPriorityNormal,
    .cb_mem = NULL,
    .cb_size = 0,
};

static const osThreadAttr_t nan_ios_tp_tx_thread_attr = {
    .name = "nan_tp_tx",
    .stack_size = 4096,
    .priority = osPriorityNormal,
    .cb_mem = NULL,
    .cb_size = 0,
};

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

static int hwaddr_to_link_local_ip6addr_cp(const uint8_t *hwaddr, char *ip6addr_cp, int cp_buf_size)
{
    ip6_addr_t ip6addr;

    if (!hwaddr || !ip6addr_cp) {
        TRACE(0, "%s arg NULL error", __func__);
        return -1;
    }

    memset(&ip6addr, 0, sizeof(ip6_addr_t));

    if (hwaddr_to_link_local_ip6addr(hwaddr, &ip6addr)) {
        TRACE(0, "%s hwaddr_to_link_local_ip6addr error", __func__);
        return -1;
    }

    if (!ip6addr_ntoa_r(&ip6addr, ip6addr_cp, cp_buf_size)) {
        TRACE(0, "%s ip6addr_ntoa_r error", __func__);
        return -1;
    }

    return 0;
}

static int nan_ios_add_neighbor(const uint8_t *hwaddr, struct netif *netif)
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

static int nan_ios_del_neighbor(const uint8_t *hwaddr, struct netif *netif)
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

static int nan_ios_socket_recv_monitor_add(int fd, socket_readable_cb_t cb, void *arg)
{
    int ret = -1;
    int i;

    if (nan_app_data.fd_mutex == NULL || fd < 0) {
        return -1;
    }

    osMutexAcquire(nan_app_data.fd_mutex, osWaitForever);
    for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
        if (nan_app_data.fd_table[i].in_use && nan_app_data.fd_table[i].fd == fd) {
            nan_app_data.fd_table[i].cb = cb;
            nan_app_data.fd_table[i].arg = arg;
            ret = 0;
            break;
        }
    }
    if (ret != 0) {
        for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
            if (!nan_app_data.fd_table[i].in_use) {
                nan_app_data.fd_table[i].fd = fd;
                nan_app_data.fd_table[i].cb = cb;
                nan_app_data.fd_table[i].arg = arg;
                nan_app_data.fd_table[i].in_use = 1;
                ret = 0;
                break;
            }
        }
    }
    osMutexRelease(nan_app_data.fd_mutex);

    return ret;
}

static int nan_ios_socket_recv_monitor_remove(int fd)
{
    int ret = -1;
    int i;

    if (nan_app_data.fd_mutex == NULL) {
        return -1;
    }

    osMutexAcquire(nan_app_data.fd_mutex, osWaitForever);
    for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
        if (nan_app_data.fd_table[i].in_use && nan_app_data.fd_table[i].fd == fd) {
            nan_app_data.fd_table[i].in_use = false;
            nan_app_data.fd_table[i].fd = -1;
            nan_app_data.fd_table[i].cb = NULL;
            nan_app_data.fd_table[i].arg = NULL;
            ret = 0;
            break;
        }
    }
    osMutexRelease(nan_app_data.fd_mutex);

    return ret;
}

static char *nan_ios_json_build(const char *key, const char *value)
{
    if (!key)
        return NULL;

    char *json = NULL;
    json_t *root = json_object();

    if (value) {
        json_t *data = json_object();
        json_object_set_new(data, "str", json_string(value));
        json_object_set_new(root, key, data);
    } else {
        json_object_set_new(root, key, json_object());
    }
    json = json_dumps(root, JSON_COMPACT);
    json_decref(root);
    return json;
}

static uint32_t nan_ios_get_tp_value_size(const char *key, uint32_t total_size)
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

static inline uint16_t nan_ios_get_le16(const uint8_t *a)
{
    return (a[1] << 8) | a[0];
}

static inline void nan_ios_put_be64(uint8_t *a, u64 val)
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

static inline u64 nan_ios_get_be64(const uint8_t *a)
{
    return (((u64)a[0]) << 56) | (((u64)a[1]) << 48) |
        (((u64)a[2]) << 40) | (((u64)a[3]) << 32) |
        (((u64)a[4]) << 24) | (((u64)a[5]) << 16) |
        (((u64)a[6]) << 8) | ((u64)a[7]);
}

static int nan_ios_gen_start_streaming_data(uint8_t **data, uint32_t *data_len)
{
    uint8_t *buf = NULL;
    uint32_t len;
    char *json = NULL;
    uint32_t json_len;

    if (!data || !data_len) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }

    json = nan_ios_json_build("startStreaming", NULL);
    if (!json) {
        TRACE(0, "%s build ios startStreaming json error", __func__);
        return -1;
    }
    json_len = strlen(json);
    len = json_len + 8;
    buf = malloc(len);
    if (!buf) {
        TRACE(0, "%s alloc buf erro", __func__);
        free(json);
        return -1;
    }
    nan_ios_put_be64(buf, (u64)json_len);
    memcpy(buf + 8, json, json_len);
    free(json);

    *data = buf;
    *data_len = len;

    return 0;
}

static void nan_ios_rel_start_stream_data(uint8_t *data)
{
    if (data) {
        free(data);
    }
}

static void nan_ios_recv_thread(void *arg)
{
    int i, ret, max_fd;
    fd_set readset;
    struct timeval tv;
    fd_entry_t snapshot[SOCKET_IPV6_MAX_FDS];

    (void)arg;

    while (nan_app_data.recv_running) {
        FD_ZERO(&readset);
        max_fd = -1;

        osMutexAcquire(nan_app_data.fd_mutex, osWaitForever);
        memcpy(snapshot, nan_app_data.fd_table, sizeof(nan_app_data.fd_table));
        osMutexRelease(nan_app_data.fd_mutex);

        for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
            if (snapshot[i].in_use) {
                FD_SET(snapshot[i].fd, &readset);
                if (snapshot[i].fd > max_fd) {
                    max_fd = snapshot[i].fd;
                }
            }
        }

        if (max_fd < 0) {
            osDelay(100);
            continue;
        }

        tv.tv_sec = 1;
        tv.tv_usec = 0;

        ret = select(max_fd + 1, &readset, NULL, NULL, &tv);
        if (ret <= 0) {
            continue;
        }

        for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
            if (snapshot[i].in_use && FD_ISSET(snapshot[i].fd, &readset)) {
                if (snapshot[i].cb) {
                    snapshot[i].cb(snapshot[i].fd, snapshot[i].arg);
                }
            }
        }
    }

    osThreadExit();
}

static int nan_ios_socket_recv_start(void)
{
    if (nan_app_data.recv_running) {
        return 0;
    }

    if (nan_app_data.fd_mutex == NULL) {
        nan_app_data.fd_mutex = osMutexNew(&nan_ios_fd_mutex_attr);
        if (nan_app_data.fd_mutex == NULL) {
            return -1;
        }
    }

    nan_app_data.recv_running = 1;

    nan_app_data.recv_thread = osThreadNew(nan_ios_recv_thread, NULL, &nan_ios_recv_thread_attr);
    if (nan_app_data.recv_thread == NULL) {
        nan_app_data.recv_running = 0;
        return -1;
    }

    return 0;
}

static int nan_ios_socket_recv_stop(void)
{
    if (!nan_app_data.recv_running) {
        return 0;
    }

    nan_app_data.recv_running = 0;

    /* Wait for the recv thread to observe the flag and exit so that it no
     * longer touches fd_table/sessions before we tear them down. */
    if (nan_app_data.recv_thread) {
        uint8_t wait_count = 100;
        while (nan_app_data.recv_thread && wait_count) {
            osDelay(10);
            wait_count--;
        }
        nan_app_data.recv_thread = NULL;
    }

    return 0;
}

static void nan_ios_tp_rx(struct nan_ios_session *session, uint8_t *data, uint32_t len)
{
    uint32_t cur_tick;

    (void)data;

    if (!session || !len) {
        return;
    }

    if (0 == session->rx_start_tick) {
        session->rx_start_tick = hal_fast_sys_timer_get();
        session->rx_end_tick = session->rx_start_tick + MS_TO_FAST_TICKS(1000);
    }

    cur_tick = hal_fast_sys_timer_get();
    session->rx_bytes_total += len;
    if (cur_tick >= session->rx_end_tick) {
        session->rx_rate_kbps = session->rx_bytes_total * 8 / 1024;
        TRACE(0, "\n\n[nan recv] %u.0 - %u.0 sec, recv %4d KBytes,Bandwidth %5u Kbits/sec\n",
                session->rx_seqnum, session->rx_seqnum + 1,
                session->rx_bytes_total / 1024, session->rx_rate_kbps);
        session->rx_start_tick = 0;
        session->rx_seqnum++;
        session->rx_bytes_total_10s += session->rx_bytes_total;
        session->rx_bytes_total = 0;
        if (session->rx_seqnum % 10 == 0) {
            session->rx_rate_kbps = session->rx_bytes_total_10s * 8 / 1024 / 10;
            TRACE(0, "\n\n[nan recv 10s stat] Recv %4d KBytes, Bandwidth %5u Kbits/sec\n",
                    session->rx_bytes_total_10s / 1024, session->rx_rate_kbps);
            session->rx_bytes_total_10s = 0;
        }
    }
}

static void nan_ios_tp_tx_task(void *arg)
{
    struct nan_ios_session *session = (struct nan_ios_session *)arg;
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
    uint8_t tx_burst = NAN_IOS_TCP_TEST_TX_BURST_CNT;
    struct sockaddr_in6 dst_addr;
    int fd = -1;

    if (!session) {
        TRACE(0, "%s arg NULL error", __func__);
        goto exit;
    }

    fd = session->fd;
    TRACE(0, "%s fd %d", __func__, fd);
    if (fd < 0) {
        TRACE(0, "%s fd %d error", __func__, fd);
        goto exit;
    }

    send_buf_size = mtu - 40; // ipv6 header size
    if (session->protocol == NAN_IOS_TCP) {
        send_buf_size -= 20; // tcp header size
    }
    if (session->protocol == NAN_IOS_UDP) {
        send_buf_size -= 8; // udp header size
    }
    send_value_size = nan_ios_get_tp_value_size(key, send_buf_size - 8);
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

    send_json = (uint8_t *)nan_ios_json_build(key, (const char *)send_value);
    if (!send_json) {
        TRACE(0, "%s build json error", __func__);
        goto exit;
    }
    send_json_len = strlen((const char *)send_json);
    TRACE(0, "%s send_json_len %d, send_buf_size %d", __func__, send_json_len, send_buf_size);

    send_buf = calloc(1, send_buf_size);
    if (!send_buf) {
        TRACE(0, "%s send_buf NULL error", __func__);
        goto exit;
    }
    nan_ios_put_be64(send_buf, send_json_len);
    memcpy(send_buf + 8, send_json, send_json_len);

    if (session->protocol == NAN_IOS_UDP) {
        memset(&dst_addr, 0, sizeof(struct sockaddr_in6));
        dst_addr.sin6_family = AF_INET6;
        inet6_aton(session->peer_ip6addr_cp, &dst_addr.sin6_addr);
        dst_addr.sin6_port = htons(session->peer_port);
    }

    while (1) {
        if (session->tx_terminate) {
            TRACE(0, "%s terminate", __func__);
            break;
        }
        if (!session->tx_running) {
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
                TRACE(0, "\n\n[nan send 10s stat] Transfer %4d KBytes, Bandwidth %5u Kbits/sec\n",
                        total_num_10s * send_buf_size / 1024, tx_rate_kbps);
                total_num_10s = 0;
            }
        }

        if (session->protocol == NAN_IOS_TCP) {
            if (send(fd, send_buf, send_buf_size, 0) < 0) {
                TRACE(0, "%s send fail", __func__);
                break;
            }
        }
        if (session->protocol == NAN_IOS_UDP) {
            if (sendto(fd, send_buf, send_buf_size, 0, (struct sockaddr *)&dst_addr, sizeof(dst_addr)) < 0) {
                TRACE(0, "%s sendto fail", __func__);
                break;
            }
        }

        /* Yield CPU to same-priority tasks (e.g. the recv thread) to avoid
         * starving them in this tight send loop. TCP relies on flow control
         * (send blocks when the buffer is full) so it only yields every
         * burst; UDP has no flow control and must yield every iteration. */
        if (session->protocol == NAN_IOS_TCP) {
            if (--tx_burst == 0) {
                osDelay(1);
                tx_burst = NAN_IOS_TCP_TEST_TX_BURST_CNT;
            }
        } else {
            osDelay(1);
        }
    }

exit:
    if (send_value) {
        free(send_value);
    }
    if (send_json) {
        free(send_json);
    }
    if (send_buf) {
        free(send_buf);
    }
    if (session) {
        session->tx_running = false;
        session->tx_thread = NULL;
    }
    osThreadExit();
}

static void nan_ios_tp_tx_task_stop(struct nan_ios_session *session)
{
    if (!session || !session->tx_thread) {
        return;
    }

    session->tx_running = false;
    session->tx_terminate = true;

    TRACE(0, "%s wait tx task terminate start", __func__);
    uint8_t wait_count = 200;
    while (wait_count) {
        if (session->tx_thread) {
            osDelay(10);
            wait_count--;
        } else {
            TRACE(0, "%s tx task terminate", __func__);
            break;
        }
        if (wait_count % 10 == 0) {
            TRACE(0, "%s wait tx task terminate ...", __func__);
        }
    }
    TRACE(0, "%s wait tx task terminate end", __func__);
}

static struct nan_ios_session *nan_ios_session_get_by_peer_ndi(uint8_t *ndi)
{
    struct nan_ios_session *iter = NULL, *session = NULL;

    if (!ndi)
        return NULL;
    dlist_for_each_entry(iter, &nan_app_data.sessions, struct nan_ios_session, list)
    {
        if (memcmp(iter->peer_ndi, ndi, ETH_ALEN) == 0) {
            session = iter;
            break;
        }
    }
    return session;
}

static void nan_ios_session_dump(struct nan_ios_session *session)
{
    int fd;

    if (!session)
        return;

    /* Prefer the data socket; fall back to the listen socket for a TCP server
     * that has not yet accepted a connection. */
    fd = session->fd >= 0 ? session->fd : session->listen_fd;
    if (fd < 0)
        return;

    TRACE(0, "session_%d %s %s", fd,
            session->local_role == NAN_IOS_CLIENT ? "Client" : "Server",
            session->protocol == NAN_IOS_TCP ? "TCP" : "UDP");
    TRACE(0, "session_%d local ipv6 %s(%d)", fd, session->local_ip6addr_cp, session->local_port);
    TRACE(0, "session_%d peer  ipv6 %s(%d)", fd, session->peer_ip6addr_cp, session->peer_port);
}

static void nan_ios_session_free(struct nan_ios_session *session)
{
    if (!session)
        return;

    /* Stop the per-session TX throughput task first so it no longer touches
     * session->fd before we close it. */
    nan_ios_tp_tx_task_stop(session);

    if (session->fd >= 0) {
        nan_ios_socket_recv_monitor_remove(session->fd);
        close(session->fd);
        session->fd = -1;
    }

    if (session->listen_fd >= 0) {
        nan_ios_socket_recv_monitor_remove(session->listen_fd);
        close(session->listen_fd);
        session->listen_fd = -1;
    }

    /* Remove the static IPv6 neighbor we added for this peer NDI. */
    if (p_netif_ap) {
        nan_ios_del_neighbor(session->peer_ndi, p_netif_ap);
    }

    dlist_del(&session->list);
    free(session);
}

static void nan_ios_sessions_clear(void)
{
    struct nan_ios_session *iter = NULL, *iter_next = NULL;

    dlist_for_each_entry_safe(iter, iter_next, &nan_app_data.sessions,
                              struct nan_ios_session, list)
    {
        nan_ios_session_free(iter);
    }
}

/* Handle a socket error / peer-closed connection detected in the recv callback.
 *
 * Two cases are distinguished by comparing the signaled fd with the session
 * sockets:
 *  - fd == session->listen_fd: the TCP server listen socket broke. The whole
 *    session is torn down (TX task stopped, sockets closed, IPv6 neighbor
 *    removed, session freed) and the user disconnected callback is invoked
 *    with a snapshot of the peer addresses.
 *  - fd == session->fd: the data socket (client side, or the TCP server
 *    accepted socket) broke. Only that fd is removed from the monitor and
 *    closed; for a TCP server the listen socket is kept alive to serve other
 *    clients. The disconnected callback is still reported for this peer.
 */
static void nan_ios_socket_error_handle(int fd, struct nan_ios_session *session)
{
    uint8_t peer_nmi[ETH_ALEN];
    uint8_t peer_ndi[ETH_ALEN];

    if (!session) {
        nan_ios_socket_recv_monitor_remove(fd);
        close(fd);
        return;
    }

    if (fd == session->listen_fd) {
        /* TCP server listen socket broke: tear down the whole session. */
        memcpy(peer_nmi, session->peer_nmi, ETH_ALEN);
        memcpy(peer_ndi, session->peer_ndi, ETH_ALEN);

        nan_ios_session_free(session);

        if (nan_app_data.evt.nan_ios_disconnected) {
            nan_app_data.evt.nan_ios_disconnected(peer_nmi, peer_ndi);
        }
    } else {
        /* Data socket (client or TCP server accepted socket) broke. */
        nan_ios_socket_recv_monitor_remove(fd);
        close(fd);
        if (fd == session->fd) {
            session->fd = -1;
        }

        if (nan_app_data.evt.nan_ios_disconnected) {
            nan_app_data.evt.nan_ios_disconnected(session->peer_nmi, session->peer_ndi);
        }
    }
}

static void nan_ios_socket_readable_cb(int fd, void *arg)
{
    int recv_len;
    struct nan_ios_session *session = (struct nan_ios_session *)arg;
    struct sockaddr_in6 peer;
    socklen_t addr_len = sizeof(peer);

    recv_len = recvfrom(fd, session->recv_buf, sizeof(session->recv_buf), 0,
                        (struct sockaddr *)&peer, &addr_len);
    if (recv_len > 0) {
        if (session->throughput_test) {
            nan_ios_tp_rx(session, session->recv_buf, recv_len);
        } else {
            if (nan_app_data.evt.nan_ios_recv) {
                nan_app_data.evt.nan_ios_recv(session->recv_buf, recv_len);
            }
        }
    } else if (recv_len == 0) {
        /* Peer gracefully closed the connection (TCP only). */
        if (session->protocol == NAN_IOS_TCP) {
            nan_ios_socket_error_handle(fd, session);
        }
    } else {
        switch (errno) {
            // case EWOULDBLOCK:
            case EAGAIN:
            case EINTR:
                break;
            case ECONNRESET:
            case ECONNREFUSED:
            case ENOTCONN:
            case EPIPE:
            case EBADF:
            case ESHUTDOWN:
            default:
                TRACE(0, "%s recvfrom error %d", __func__, errno);
                nan_ios_socket_error_handle(fd, session);
                break;
        }
    }
}

static void nan_ios_socket_tcp_server_listen_cb(int fd, void *arg)
{
    int cli_fd;
    struct nan_ios_session *session = (struct nan_ios_session *)arg;
    struct sockaddr_in6 cli_addr;
    socklen_t addr_len = sizeof(cli_addr);

    cli_fd = accept(fd, (struct sockaddr *)&cli_addr, &addr_len);
    if (cli_fd < 0) {
        TRACE(0, "%s accept %d error", __func__, cli_fd);
        return;
    }
    session->peer_port = ntohs(cli_addr.sin6_port);
    /* Save the accepted connected socket as the data socket for this session. */
    session->fd = cli_fd;
    nan_ios_socket_recv_monitor_add(cli_fd, nan_ios_socket_readable_cb, session);

    /* If a TX throughput test was requested before the client connected,
     * start it now that the data socket is available. */
    if (session->tx_pending) {
        session->tx_pending = false;
        session->tx_running = true;
        session->tx_terminate = false;
        session->tx_thread = osThreadNew(nan_ios_tp_tx_task, session, &nan_ios_tp_tx_thread_attr);
        if (session->tx_thread == NULL) {
            TRACE(0, "%s tx test thread create error", __func__);
            session->tx_running = false;
        }
    }
}

static int nan_ios_connected_tcp_client_handle(struct nan_ios_session *session)
{
    int fd = -1;
    struct sockaddr_in6 local_addr, peer_addr;
    uint8_t *start_stream_data = NULL;
    uint32_t start_stream_data_len = 0;
    uint8_t start_stream_send_count = 10;

    memset(&local_addr, 0, sizeof(struct sockaddr_in6));
    local_addr.sin6_family = AF_INET6;
    inet6_aton(session->local_ip6addr_cp, &local_addr.sin6_addr);
    local_addr.sin6_port = htons(session->local_port);

    memset(&peer_addr, 0, sizeof(struct sockaddr_in6));
    peer_addr.sin6_family = AF_INET6;
    inet6_aton(session->peer_ip6addr_cp, &peer_addr.sin6_addr);
    peer_addr.sin6_port = htons(session->peer_port);

    fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (fd < 0) {
        TRACE(0, "%s tcp socket error fd %d", __func__, fd);
        return -1;
    }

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

    if (nan_ios_socket_recv_monitor_add(fd, nan_ios_socket_readable_cb, session)) {
        TRACE(0, "%s nan_ios_socket_recv_monitor_add error", __func__);
        close(fd);
        return -1;
    }

    if (nan_ios_gen_start_streaming_data(&start_stream_data, &start_stream_data_len)) {
        TRACE(0, "%s gen start_streaming_data error", __func__);
        nan_ios_socket_recv_monitor_remove(fd);
        close(fd);
        return -1;
    }
    while (start_stream_send_count--) {
        if (send(fd, start_stream_data, start_stream_data_len, 0) < 0) {
            TRACE(0, "%s send start_streaming_data error", __func__);
            nan_ios_rel_start_stream_data(start_stream_data);
            nan_ios_socket_recv_monitor_remove(fd);
            close(fd);
            return -1;
        }
    }
    nan_ios_rel_start_stream_data(start_stream_data);
    return fd;
}

static int nan_ios_connected_udp_client_handle(struct nan_ios_session *session)
{
    int fd = -1;
    struct sockaddr_in6 local_addr, peer_addr;
    uint8_t *start_stream_data = NULL;
    uint32_t start_stream_data_len = 0;
    uint8_t start_stream_send_count = 10;

    memset(&local_addr, 0, sizeof(struct sockaddr_in6));
    local_addr.sin6_family = AF_INET6;
    inet6_aton(session->local_ip6addr_cp, &local_addr.sin6_addr);
    local_addr.sin6_port = htons(session->local_port);

    memset(&peer_addr, 0, sizeof(struct sockaddr_in6));
    peer_addr.sin6_family = AF_INET6;
    inet6_aton(session->peer_ip6addr_cp, &peer_addr.sin6_addr);
    peer_addr.sin6_port = htons(session->peer_port);

    fd = socket(AF_INET6, SOCK_DGRAM, 0);
    if (fd < 0) {
        TRACE(0, "%s udp socket error fd %d", __func__, fd);
        return -1;
    }

    if (bind(fd, (struct sockaddr *)&local_addr, sizeof(local_addr))) {
        TRACE(0, "%s bind local addr error", __func__);
        close(fd);
        return -1;
    }

    if (nan_ios_socket_recv_monitor_add(fd, nan_ios_socket_readable_cb, session)) {
        TRACE(0, "%s nan_ios_socket_recv_monitor_add error", __func__);
        close(fd);
        return -1;
    }

    if (nan_ios_gen_start_streaming_data(&start_stream_data, &start_stream_data_len)) {
        TRACE(0, "%s gen start_streaming_data error", __func__);
        nan_ios_socket_recv_monitor_remove(fd);
        close(fd);
        return -1;
    }
    while (start_stream_send_count--) {
        if (sendto(fd, start_stream_data, start_stream_data_len, 0, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0) {
            TRACE(0, "%s send start_streaming_data error", __func__);
            nan_ios_rel_start_stream_data(start_stream_data);
            nan_ios_socket_recv_monitor_remove(fd);
            close(fd);
            return -1;
        }
    }
    nan_ios_rel_start_stream_data(start_stream_data);
    return fd;
}

static int nan_ios_connected_tcp_server_handle(struct nan_ios_session *session)
{
    int fd = -1;
    struct sockaddr_in6 addr;

    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(session->local_port);
    addr.sin6_addr = in6addr_any;

    fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (fd < 0) {
        TRACE(0, "%s socket error fd %d", __func__, fd);
        return -1;
    }

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        TRACE(0, "%s bind error", __func__);
        close(fd);
        return -1;
    }

    if (listen(fd, 128) < 0) {
        TRACE(0, "%s listen error", __func__);
        close(fd);
        return -1;
    }

    if (nan_ios_socket_recv_monitor_add(fd, nan_ios_socket_tcp_server_listen_cb, session)) {
        TRACE(0, "%s nan_ios_socket_recv_monitor_add error", __func__);
        close(fd);
        return -1;
    }

    return fd;
}

static int nan_ios_connected_udp_server_handle(struct nan_ios_session *session)
{
    int fd = -1;
    struct sockaddr_in6 addr;

    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(session->local_port);
    addr.sin6_addr = in6addr_any;

    fd = socket(AF_INET6, SOCK_DGRAM, 0);
    if (fd < 0) {
        TRACE(0, "%s socket error fd %d", __func__, fd);
        return -1;
    }

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        TRACE(0, "%s bind error", __func__);
        close(fd);
        return -1;
    }

    if (nan_ios_socket_recv_monitor_add(fd, nan_ios_socket_readable_cb, session)) {
        TRACE(0, "%s nan_ios_socket_recv_monitor_add error", __func__);
        close(fd);
        return -1;
    }

    return fd;
}

static int nan_ios_disconnected_tcp_client_handle(struct nan_ios_session *session)
{
    nan_ios_tp_tx_task_stop(session);
    return 0;
}

static int nan_ios_disconnected_tcp_server_handle(struct nan_ios_session *session)
{
    nan_ios_tp_tx_task_stop(session);
    return 0;
}

static int nan_ios_disconnected_udp_client_handle(struct nan_ios_session *session)
{
    nan_ios_tp_tx_task_stop(session);
    return 0;
}

static int nan_ios_disconnected_udp_server_handle(struct nan_ios_session *session)
{
    nan_ios_tp_tx_task_stop(session);
    return 0;
}

int nan_ios_init(enum nan_ios_role role, enum nan_ios_protocol protocol, struct nan_ios_evt *evt)
{
    if (nan_app_data.inited) {
        TRACE(0, "%s already inited", __func__);
        return -1;
    }
    memset(&nan_app_data, 0, sizeof(struct nan_ios_app));
    if (nan_ios_socket_recv_start()) {
        TRACE(0, "%s nan_ios_socket_recv_start error", __func__);
        return -1;
    }
    nan_app_data.role = role;
    nan_app_data.protocol = protocol;
    if (evt) {
        memcpy(&nan_app_data.evt, evt, sizeof(struct nan_ios_evt));
    }
    dlist_init(&nan_app_data.sessions);
    p_netif_ap = bwifi_lwip_get_netif(WIFI_IF_SOFTAP);
    nan_app_data.inited = true;

    return 0;
}

int nan_ios_deinit(void)
{
    if (!nan_app_data.inited) {
        TRACE(0, "%s not inited", __func__);
        return -1;
    }

    /* Stop the recv monitor thread first and wait for it to exit so that it
     * no longer invokes readable callbacks on sessions/fds we are about to
     * tear down. */
    nan_ios_socket_recv_stop();

    /* Tear down every active session: stop TX task, close socket, remove the
     * IPv6 neighbor and free the session struct. */
    nan_ios_sessions_clear();

    /* Clear any leftover fd monitor entries (e.g. TCP server listen sockets
     * that were not bound to a session) and delete the mutex. */
    if (nan_app_data.fd_mutex) {
        int i;
        osMutexAcquire(nan_app_data.fd_mutex, osWaitForever);
        for (i = 0; i < SOCKET_IPV6_MAX_FDS; i++) {
            if (nan_app_data.fd_table[i].in_use && nan_app_data.fd_table[i].fd >= 0) {
                close(nan_app_data.fd_table[i].fd);
            }
            nan_app_data.fd_table[i].in_use = false;
            nan_app_data.fd_table[i].fd = -1;
            nan_app_data.fd_table[i].cb = NULL;
            nan_app_data.fd_table[i].arg = NULL;
        }
        osMutexRelease(nan_app_data.fd_mutex);
        osMutexDelete(nan_app_data.fd_mutex);
        nan_app_data.fd_mutex = NULL;
    }

    /* Bring the softap netif link down if we previously brought it up. */
    if (nan_app_data.netif_link_up) {
        bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_DOWN);
        nan_app_data.netif_link_up = false;
    }

    memset(&nan_app_data, 0, sizeof(struct nan_ios_app));
    return 0;
}

void nan_ios_ndp_connected_handle(uint8_t *peer_nmi, uint8_t *peer_ndi, uint16_t peer_port,
                                  uint8_t *local_ndi, uint16_t local_port)
{
    int fd = -1;
    struct nan_ios_session *session = NULL;
    bool new_session = false;
    bool link_up_by_self = false;
    bool neighbor_added = false;

    if (!peer_nmi || !peer_ndi || !local_ndi || !local_port) {
        TRACE(0, "%s arg error", __func__);
        return;
    }

    if (nan_app_data.role == NAN_IOS_CLIENT && !peer_port) {
        TRACE(0, "%s no peer port error", __func__);
        goto exit;
    }

    if (nan_app_data.netif_link_up == false) {
        if (!p_netif_ap) {
            TRACE(0, "%s netif NULL error", __func__);
            return;
        }
        TRACE(0, "%s netif_ap num %d", __func__, p_netif_ap->num);
        bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_UP);
        nan_app_data.netif_link_up = true;
        link_up_by_self = true;
    }

    if (nan_ios_add_neighbor(peer_ndi, p_netif_ap)) {
        TRACE(0, "%s add neighbor error", __func__);
        if (link_up_by_self) {
            bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_DOWN);
            nan_app_data.netif_link_up = false;
        }
        return;
    }
    neighbor_added = true;

    session = nan_ios_session_get_by_peer_ndi(peer_ndi);
    if (!session) {
        session = malloc(sizeof(struct nan_ios_session));
        if (!session) {
            TRACE(0, "%s session alloc error", __func__);
            return;
        }
        memset(session, 0, sizeof(struct nan_ios_session));
        session->fd = -1;
        session->listen_fd = -1;
        new_session = true;
    }
    session->local_role = nan_app_data.role;
    session->protocol = nan_app_data.protocol;
    memcpy(session->local_ndi, local_ndi, ETH_ALEN);
    memcpy(session->peer_nmi, peer_nmi, ETH_ALEN);
    memcpy(session->peer_ndi, peer_ndi, ETH_ALEN);
    if (hwaddr_to_link_local_ip6addr_cp(session->local_ndi, session->local_ip6addr_cp, IP6_ADDR_CP_SIZE_MAX)) {
        TRACE(0, "%s hwaddr_to_link_local_ip6addr_cp error", __func__);
        goto exit;
    }
    if (hwaddr_to_link_local_ip6addr_cp(session->peer_ndi, session->peer_ip6addr_cp, IP6_ADDR_CP_SIZE_MAX)) {
        TRACE(0, "%s hwaddr_to_link_local_ip6addr_cp error", __func__);
        goto exit;
    }
    session->local_port = local_port;
    session->peer_port = peer_port;

    if (nan_app_data.protocol == NAN_IOS_TCP) {
        if (nan_app_data.role == NAN_IOS_CLIENT) {
            fd = nan_ios_connected_tcp_client_handle(session);
        } else if (nan_app_data.role == NAN_IOS_SERVER) {
            fd = nan_ios_connected_tcp_server_handle(session);
        } else {
            TRACE(0, "%s role %d error", __func__, nan_app_data.role);
            goto exit;
        }
    } else if (nan_app_data.protocol == NAN_IOS_UDP) {
        if (nan_app_data.role == NAN_IOS_CLIENT) {
            fd = nan_ios_connected_udp_client_handle(session);
        } else if (nan_app_data.role == NAN_IOS_SERVER) {
            fd = nan_ios_connected_udp_server_handle(session);
        } else {
            TRACE(0, "%s role %d error", __func__, nan_app_data.role);
            goto exit;
        }
    } else {
        TRACE(0, "%s protocol %d error", __func__, nan_app_data.protocol);
        goto exit;
    }

exit:
    if (fd < 0) {
        if (neighbor_added && p_netif_ap) {
            nan_ios_del_neighbor(peer_ndi, p_netif_ap);
        }
        if (link_up_by_self) {
            bwifi_net_link_status_change(WIFI_IF_SOFTAP, LINK_DOWN);
            nan_app_data.netif_link_up = false;
        }
        if (new_session && session) {
            free(session);
        }
    } else {
        if (nan_app_data.protocol == NAN_IOS_TCP && nan_app_data.role == NAN_IOS_SERVER) {
            /* TCP server: the returned fd is the listen socket; the data
             * socket (session->fd) is obtained later via accept(). */
            session->listen_fd = fd;
        } else {
            session->fd = fd;
        }
        nan_ios_session_dump(session);
        if (new_session) {
            dlist_add_tail(&nan_app_data.sessions, &session->list);
        }
        if (nan_app_data.evt.nan_ios_connected) {
            nan_app_data.evt.nan_ios_connected(session->peer_nmi, session->peer_ndi);
        }
    }
}

void nan_ios_ndp_disconnected_handle(uint8_t *peer_ndi)
{
    int ret = -1;
    struct nan_ios_session *session = NULL;
    uint8_t peer_nmi[ETH_ALEN];
    uint8_t saved_peer_ndi[ETH_ALEN];

    session = nan_ios_session_get_by_peer_ndi(peer_ndi);
    if (!session) {
        TRACE(0, "%s not find session error", __func__);
        return;
    }

    if (nan_app_data.protocol == NAN_IOS_TCP) {
        if (nan_app_data.role == NAN_IOS_CLIENT) {
            ret = nan_ios_disconnected_tcp_client_handle(session);
        } else if (nan_app_data.role == NAN_IOS_SERVER) {
            ret = nan_ios_disconnected_tcp_server_handle(session);
        } else {
            TRACE(0, "%s role %d error", __func__, nan_app_data.role);
            return;
        }
    } else if (nan_app_data.protocol == NAN_IOS_UDP) {
        if (nan_app_data.role == NAN_IOS_CLIENT) {
            ret = nan_ios_disconnected_udp_client_handle(session);
        } else if (nan_app_data.role == NAN_IOS_SERVER) {
            ret = nan_ios_disconnected_udp_server_handle(session);
        } else {
            TRACE(0, "%s role %d error", __func__, nan_app_data.role);
            return;
        }
    } else {
        TRACE(0, "%s protocol %d error", __func__, nan_app_data.protocol);
        return;
    }

    if (ret == 0) {
        /* Snapshot the peer addresses before freeing the session, since the
         * disconnected event callback still needs them. */
        memcpy(peer_nmi, session->peer_nmi, ETH_ALEN);
        memcpy(saved_peer_ndi, session->peer_ndi, ETH_ALEN);

        nan_ios_session_free(session);

        if (nan_app_data.evt.nan_ios_disconnected) {
            nan_app_data.evt.nan_ios_disconnected(peer_nmi, saved_peer_ndi);
        }
    }
}

int nan_ios_tp_test(uint8_t *peer_ndi, bool tx, bool start)
{
    struct nan_ios_session *session = NULL;

    if (!peer_ndi) {
        TRACE(0, "%s arg NULL error", __func__);
        return -1;
    }

    session = nan_ios_session_get_by_peer_ndi(peer_ndi);
    if (!session) {
        TRACE(0, "%s not find session error", __func__);
        return -1;
    }

    if (tx) {
        if (start) {
            if (session->tx_thread) {
                TRACE(0, "%s tx test task already setup, tx test continue", __func__);
                session->tx_terminate = false;
                session->tx_running = true;
            } else if (session->protocol == NAN_IOS_TCP &&
                       session->local_role == NAN_IOS_SERVER &&
                       session->fd < 0) {
                /* TCP server has no accepted connection yet; defer TX task
                 * creation until accept() provides a data socket. */
                TRACE(0, "%s tx test pending until client connected", __func__);
                session->tx_pending = true;
            } else {
                session->tx_running = true;
                session->tx_terminate = false;
                session->tx_thread = osThreadNew(nan_ios_tp_tx_task, session, &nan_ios_tp_tx_thread_attr);
                if (session->tx_thread == NULL) {
                    TRACE(0, "%s tx test thread create error", __func__);
                    session->tx_running = false;
                    return -1;
                }
            }
        } else {
            if (session->tx_pending) {
                /* TX was deferred waiting for accept(); cancel the pending
                 * request instead of stopping a non-existent task. */
                TRACE(0, "%s tx test pending canceled", __func__);
                session->tx_pending = false;
                return 0;
            }
            if (!session->tx_thread) {
                TRACE(0, "%s tx test task not setup", __func__);
                return -1;
            }
            TRACE(0, "%s tx test stop", __func__);
            session->tx_running = false;
            session->tx_terminate = true;
        }
    } else {
        if (start) {
            session->throughput_test = true;
            session->rx_start_tick = 0;
            session->rx_end_tick = 0;
            session->rx_bytes_total = 0;
            session->rx_bytes_total_10s = 0;
            session->rx_seqnum = 0;
            session->rx_rate_kbps = 0;
            TRACE(0, "%s rx test start", __func__);
        } else {
            session->throughput_test = false;
            TRACE(0, "%s rx test stop", __func__);
        }
    }

    return 0;
}
