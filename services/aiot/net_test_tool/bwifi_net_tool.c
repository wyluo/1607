/***************************************************************************
 *
 * Copyright 2023 BES.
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
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include "hal_timer.h"
#include "cmsis_os.h"
#include "lwip/ip.h"
#include "lwip/inet.h"
#include "lwip/api.h"
#include "lwip/sockets.h"
#include "lwip/timeouts.h"
#include "bwifi_net_tool.h"
#include "bwifi_interface.h"
#include "math.h"

#define DNS_QUERY_DEFAULT_TIMEOUT 10000 //10s
#define TCP_QUERY_DEFAULT_PORT 80
/* icmp related */
#define PBUF_IP_HLEN 20 //IPv4
#define ICMP_HEAD_SIZE (sizeof(struct icmp_echo_hdr))
#define HEAD_SIZE (ICMP_HEAD_SIZE + PBUF_IP_HLEN)
#define ICMP_ER 0    /* echo reply */
#define ICMP_DUR 3    /* destination unreachable */
#define ICMP_SQ 4    /* source quench */
#define ICMP_RD 5    /* redirect */
#define ICMP_ECHO 8 /* echo */

struct icmp_echo_hdr
{
    uint8_t type;
    uint8_t code;
    uint16_t chksum;
    uint16_t id;
    uint16_t seqno;
} __attribute__((packed));

osSemaphoreDef(semaphore);
osSemaphoreDef(semaphore_wait);

static uint16_t bes_lwip_standard_chksum(const void *dataptr, int len)
{
#define FOLD_U32T(u) ((uint32_t)(((u) >> 16) + ((u)&0x0000ffffUL)))
#define SWAP_BYTES_IN_WORD(w) (((w)&0xff) << 8) | (((w)&0xff00) >> 8)
    const uint8_t *pb = (const uint8_t *)dataptr;
    const uint16_t *ps;
    uint16_t t = 0;
    uint32_t sum = 0;
    int odd = ((unsigned int)pb & 1);

    /* Get aligned to u16_t */
    if (odd && len > 0) {
        ((uint8_t *)&t)[1] = *pb++;
        len--;
    }

    /* Add the bulk of the data */
    ps = (const uint16_t *)(const void *)pb;
    while (len > 1) {
        sum += *ps++;
        len -= 2;
    }

    /* Consume left-over byte, if any */
    if (len > 0) {
        ((uint8_t *)&t)[0] = *(const uint8_t *)ps;
    }

    /* Add end bytes */
    sum += t;

    /* Fold 32-bit sum to 16 bits
     calling this twice is probably faster than if statements... */
    sum = FOLD_U32T(sum);
    sum = FOLD_U32T(sum);

    /* Swap if alignment was odd */
    if (odd) {
        sum = SWAP_BYTES_IN_WORD(sum);
    }

    return (uint16_t)sum;
}

static uint16_t bes_inet_chksum(const void *dataptr, uint16_t len)
{
    return (uint16_t) ~(unsigned int)bes_lwip_standard_chksum(dataptr, len);
}

void calulate_ping_performance(struct ping_ctx *ctx)
{
    int qui_once = 0;
    ctx->p_all_time += ctx->p_once;
    ctx->p_avg = (float)ctx->p_all_time/ctx->reply_count;
    if(ctx->p_once > ctx->p_max) {
        ctx->p_max = ctx->p_once;
    }

    if(ctx->p_once < ctx->p_min) {
        ctx->p_min = ctx->p_once ;
    }

    if(ctx->reply_count == 1) {
        ctx->p_last = ctx->p_once;
        ctx->p_min = ctx->p_once;
    } else {
        qui_once = abs(ctx->p_once - ctx->p_last);
    }

    ctx->p_last = ctx->p_once;
    ctx->p_all_qui += qui_once;
    ctx->p_qui_avg = (float)ctx->p_all_qui/ctx->reply_count;

    NET_TOOL_DEBUG_PRINT("p_all_time = %d, reply_count = %d, p_avg = %f, p_qui_avg = %f, p_min =%d\n", \
            ctx->p_all_time, ctx->reply_count, ctx->p_avg, ctx->p_qui_avg, ctx->p_min);
}

static void bes_ping_prepare_echo(struct icmp_echo_hdr *iecho, uint16_t len, uint16_t seqno, uint16_t id)
{
    uint16_t i, data_len;
    uint8_t *payload = NULL;
    iecho->type = ICMP_ECHO;
    iecho->code = 0;
    iecho->chksum = 0;
    iecho->id = id;
    iecho->seqno = htons(seqno);
    data_len = len - sizeof(struct icmp_echo_hdr);
    payload = (uint8_t *)(iecho + 1);
    for (i = 0; i < data_len; i++) {
        payload[i] = (uint8_t)i;
    }

    iecho->chksum = bes_inet_chksum(iecho, len);
}

static void bes_ping_send(struct ping_ctx *ctx)
{
    ASSERT(ctx, "%s: ctx must not be null", __func__);
    struct icmp_echo_hdr *iecho;
    size_t ping_size = sizeof(struct icmp_echo_hdr) + ctx->data_size;
    memset(ctx->txbuf, 0, BUFSIZE);
    iecho = (struct icmp_echo_hdr *)ctx->txbuf;
    bes_ping_prepare_echo(iecho, (uint16_t)ping_size, ++ctx->seqno, (uint16_t)(uint32_t)ctx->threadId);
    sendto(ctx->sockfd, ctx->txbuf, ping_size, 0, (struct sockaddr *)&ctx->addr, sizeof(struct sockaddr_in));
    ctx->time = GET_CURRENT_MS();
    NET_TOOL_DEBUG_PRINT("ping:send %d bytes icmp_seq=%d %s\r\n",
               ctx->data_size, ctx->seqno, inet_ntoa(ctx->addr.sin_addr));
}

static void bes_ping_timeout(void const *arg)
{
    struct ping_ctx *ctx = (struct ping_ctx *)arg;
    if (ctx == NULL) {
        NET_TOOL_DEBUG_PRINT("%s: ctx must not be null", __func__);
    }

    if (ctx->seqno < ctx->total_count) {
        bes_ping_send(ctx); // seqno will inc
    } else if (ctx->seqno == ctx->total_count) {
        ctx->lost_count = ctx->seqno - ctx->reply_count;
        NET_TOOL_DEBUG_PRINT("send:%u, recv:%u, lose:%u\r\n", ctx->seqno, ctx->reply_count, ctx->lost_count);
        osTimerDelete(ctx->timerId);
        ctx->processing = false;
    }
}

static void bes_ping_recv(struct ping_ctx *ctx)
{
    ASSERT(ctx, "%s: ctx must not be null", __func__);
    memset(ctx->rxbuf, 0, BUFSIZE);
    int n = recvfrom(ctx->sockfd, ctx->rxbuf, BUFSIZE, 0, NULL, NULL);
    if (n >= (PBUF_IP_HLEN + sizeof(struct icmp_echo_hdr))) {
        struct icmp_echo_hdr *iecho = (struct icmp_echo_hdr *)(&ctx->rxbuf[PBUF_IP_HLEN]);
        if ((iecho->type == ICMP_ER) && (iecho->id == (uint16_t)(uint32_t)ctx->threadId)) {
            ctx->reply_count++;
            if (iecho->seqno == htons(ctx->seqno)) {
                ctx->p_once = (uint32_t)(GET_CURRENT_MS() - ctx->time);
                calulate_ping_performance(ctx);
                NET_TOOL_DEBUG_PRINT("%d bytes from %s: icmp_seq=%d time=%u ms\r\n",
                           n - HEAD_SIZE, inet_ntoa(ctx->addr.sin_addr),
                           ctx->seqno, ctx->p_once);
            } else {
                NET_TOOL_DEBUG_PRINT("unordered icmp reply. %d bytes from %s: icmp_seq=%d\r\n",
                           n - HEAD_SIZE, inet_ntoa(ctx->addr.sin_addr), ntohs(iecho->seqno));
            }
        }
    }
}

void ping_result_deal(ping_resp_t *ping_resp)
{
    if(ping_resp == NULL) {
        NET_TOOL_DEBUG_PRINT("ping_resp = NULL");
        return;
    }
    NET_TOOL_DEBUG_PRINT("success,ping_delay_avg = %f,ping_delay_max = %d,ping_delay_min = %d,\n \
                          ping_lost_cnt = %d,ping_qui_avg = %f,error_code = %d\n", \
                          ping_resp->ping_delay_avg, ping_resp->ping_delay_max, ping_resp->ping_delay_min, \
                          ping_resp->ping_lost_cnt, ping_resp->ping_qui_avg, ping_resp->error_code);
    return;
}

int self_test = 0;
void bes_ping(void *arg)
{
    ping_resp_t ping_resp;
    struct timeval tv;
    fd_set readfds;
    struct ping_ctx *ctx = (struct ping_ctx *)arg;

    if (ctx == NULL) {
        NET_TOOL_DEBUG_PRINT("%s: ctx must not be null", __func__);
    }

    ctx->sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (ctx->sockfd < 0) {
        NET_TOOL_DEBUG_PRINT("socket error\n");
        goto free;
    }

    tv.tv_sec = ctx->interval / 1000;
    tv.tv_usec = (ctx->interval % 1000) * 1000;
    if (setsockopt(ctx->sockfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) == -1) {
        NET_TOOL_DEBUG_PRINT("setsockopt error\n");
        goto out;
    }
    osTimerDef(timer, bes_ping_timeout);
    ctx->timerId = osTimerCreate(osTimer(timer), osTimerPeriodic, ctx);
    if (!ctx->timerId) {
        NET_TOOL_DEBUG_PRINT("osTimerCreate error\n");
        goto out;
    }

    osTimerStart(ctx->timerId, ctx->interval);
    ctx->processing = true;
    while (ctx->processing) {
        FD_ZERO(&readfds);
        FD_SET(ctx->sockfd, &readfds);
        if (select(ctx->sockfd + 1, &readfds, NULL, NULL, &tv) < 0)
        {
            NET_TOOL_DEBUG_PRINT("select error\n");
            goto out;
        }

        if (FD_ISSET(ctx->sockfd, &readfds))
        {
            bes_ping_recv(ctx);
        }
    }

    if(self_test) {
        ping_resp.error_code = 0;
        ping_resp.ping_count = ctx->reply_count;
        ping_resp.ping_delay_avg = ctx->p_avg;
        ping_resp.ping_delay_max = ctx->p_max;
        ping_resp.ping_delay_min = ctx->p_min;
        ping_resp.ping_lost_cnt = ctx->seqno - ctx->reply_count;
        ping_resp.ping_qui_avg = ctx->p_qui_avg;
        ctx->ping_over_callback(&ping_resp);//for self function
    }

out:
    close(ctx->sockfd);
free:
    if(!self_test) {
        osSemaphoreRelease(ctx->ping_semaphore);
        osSemaphoreWait(ctx->ping_wait_semaphore, osWaitForever);
        osSemaphoreDelete(ctx->ping_semaphore);
        osSemaphoreDelete(ctx->ping_wait_semaphore);
    }
    free(ctx);
    NET_TOOL_DEBUG_PRINT("ping exit\r\n");
    osThreadExit();
}

int bes_ping_init(const in_addr_t *ping_dst, uint32_t count, uint32_t interval, uint32_t len, uint32_t echo_level, struct ping_ctx *ctx)
{
    if (!ctx) {
        NET_TOOL_DEBUG_PRINT("malloc failed\r\n");
        return MEM_MALLOC_ERROR;
    }
    ctx->p_max = 0;
    ctx->p_min = 0;
    ctx->p_avg = 0;
    ctx->p_qui_avg = 0;
    ctx->lost_count = 0;
    ctx->p_all_time = 0;
    ctx->p_all_qui = 0;
    ctx->seqno = 0;
    ctx->interval = interval;
    ctx->data_size = len;
    ctx->total_count = count;
    ctx->echo_level = echo_level;
    ctx->reply_count = 0;
    ctx->addr.sin_family = AF_INET;
    ctx->addr.sin_addr.s_addr = *ping_dst;
    ctx->ping_semaphore = osSemaphoreCreate(osSemaphore(semaphore), 0);
    ctx->ping_wait_semaphore = osSemaphoreCreate(osSemaphore(semaphore_wait), 0);

    osThreadDef_t thread_def = {0};
    thread_def.pthread = (os_pthread)bes_ping;
    thread_def.attr.name = "ping";
    thread_def.attr.stack_size = 4096;
    thread_def.attr.priority = osPriorityNormal;
    ctx->threadId = osThreadCreate(&thread_def, ctx);

    if (!ctx->threadId) {
        NET_TOOL_DEBUG_PRINT("create ping thread failed\r\n");
        return THREAD_CREATE_ERROR;
    } else {
        NET_TOOL_DEBUG_PRINT("create ping thread succee\r\n");
    }

    return TOOL_SUCCESS;
}

int wifi_ping_query(ping_query_t *ping_query, struct ping_ctx *ctx)
{
    int ret;
    ip_addr_t ping_dst;
    int count, interval, len, echo_level;
    BWIFI_STATUS_T status;
    BWIFI_SOFTAP_STATUS_T softap_status;

    status = bwifi_get_current_status();
    softap_status = bwifi_get_softap_status();
    if ((status < BWIFI_STATUS_CONNECTED) && (softap_status != BWIFI_SOFTAP_STATUS_ON)) {
        return WIFI_STATUS_ERROR;
    }

    if(ping_query == NULL){
        return PARAMETER_ERROR;
    }

    if (ping_query->count >= 0) {
        count = ping_query->count;
    } else {
        count = PARAMETER_ERROR;
    }

    if (ping_query->timeout >= 0) {
        interval = ping_query->timeout;
    } else {
        interval = 1000;
    }

    len = 32;//for now it's
    echo_level = 0;
    if (count < 0 || interval < 0 || len < 0) {
        return PARAMETER_ERROR;
    }

    if (interval < 10 ) {
        interval = 10;
    } else if (interval > 10*1000) {
        interval = 10*1000;
    }

    if (len > 14600) {
        len = 14600;
    }

    ctx->error_code = TOOL_SUCCESS;
    ret = inet_aton(ping_query->url, &ping_dst);
    if (!ret) {
        ret = netconn_gethostbyname(ping_query->url, &ping_dst);
        if (ret) {
            ctx->error_code = PING_DNS_FAIL;
        }
    }

    ret = bes_ping_init(&(ping_dst.addr), count, interval, len, echo_level, ctx);

    return ret;
}

int dns_timeout(void)
{
    return 0;
}

int wifi_dns_query(dns_query_t *dns_query, dns_resp_t *dns_resp)
{
    int ret;
    u32_t dns_time = 0;
    ip_addr_t addr;
    BWIFI_STATUS_T status;
    BWIFI_SOFTAP_STATUS_T softap_status;

    if (dns_query == NULL || (dns_query->timeout != -1 && dns_query->timeout < 0)) {
        dns_resp->error_code = PARAMETER_ERROR;
        return PARAMETER_ERROR;
    }

    if(dns_query->timeout == -1 || dns_query->timeout == 0) {
        dns_query->timeout = DNS_QUERY_DEFAULT_TIMEOUT;
    }

    status = bwifi_get_current_status();
    softap_status = bwifi_get_softap_status();
    if ((status < BWIFI_STATUS_CONNECTED) && (softap_status != BWIFI_SOFTAP_STATUS_ON)) {
        return WIFI_STATUS_ERROR;
    }

    ret = inet_aton(dns_query->domain, &addr);
    if(!ret) {
        //NET_TOOL_DEBUG_PRINT("now dns time is %d",GET_CURRENT_MS());
        dns_time = GET_CURRENT_MS();
        ret = netconn_gethostbyname(dns_query->domain, &addr);
        sys_timeout(dns_query->timeout, (void *)dns_timeout, NULL);
        if (ret) {
            dns_resp->error_code = ret;
            return ret;
        }
    }
    //NET_TOOL_DEBUG_PRINT("now dns time is %d",GET_CURRENT_MS());
    dns_resp->time_consuming = GET_CURRENT_MS() - dns_time;
    strcpy(dns_resp->ip,inet_ntoa(addr));
    dns_resp->error_code = TOOL_SUCCESS;

    return TOOL_SUCCESS;
}

int wifi_lwip_query(lwip_resp_t *lwip_resp)
{
    return 0;
}

int net_tool_test_tcp_link(char *ip, uint16_t port)
{
    int socket_c, err;
    struct sockaddr_in addr;

    addr.sin_family = AF_INET;
    addr.sin_len = sizeof(struct sockaddr_in);
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip);

    socket_c = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_c < 0) {
        NET_TOOL_DEBUG_PRINT("get socket err:%d", errno);
        return  -1;
    }

    err = connect(socket_c, (struct sockaddr*) &addr, sizeof(struct sockaddr_in));
    if (err ==  -1) {
        NET_TOOL_DEBUG_PRINT("tcp link err:%d\n", errno);
        closesocket(socket_c);
        return  -1;
    }
    err = 1;
    if (setsockopt(socket_c, SOL_SOCKET, SO_KEEPALIVE, &err, sizeof(int)) ==  - 1) {
        NET_TOOL_DEBUG_PRINT("SO_KEEPALIVE err\n");
    }

    NET_TOOL_DEBUG_PRINT("tcp link ok\n");
    return socket_c;
}

int wifi_http_connect_query(char *url, int *time, conn_resp_t *conn_resp)
{
    conn_resp->dns_time = 0;
    conn_resp->ssl_time = 0;
    conn_resp->tcp_time = 0;
    u32_t http_connect_time = GET_CURRENT_MS();
    u32_t tcp_connect_time, dns_connect_time;
    ip_addr_t addr;
    char ipv4_addr[35];
    int sock_id = -1;
    int port = 80;
    int ret = 0;
    *time = 0;
    BWIFI_STATUS_T status;
    BWIFI_SOFTAP_STATUS_T softap_status;
    if (url == NULL) {
        return PARAMETER_ERROR;
    }

    ret = inet_aton(url, &addr);
    if(!ret) {
        dns_connect_time = GET_CURRENT_MS();
        ret = netconn_gethostbyname(url, &addr);
        conn_resp->dns_time = GET_CURRENT_MS() - dns_connect_time;
        if (ret) {
            return ret;
        }
    }

    strcpy(ipv4_addr,inet_ntoa(addr));
    status = bwifi_get_current_status();
    softap_status = bwifi_get_softap_status();
    if ((status >= BWIFI_STATUS_CONNECTED) || (softap_status == BWIFI_SOFTAP_STATUS_ON)) {
        tcp_connect_time = GET_CURRENT_MS();
        sock_id = net_tool_test_tcp_link(ipv4_addr, port);
        conn_resp->tcp_time = GET_CURRENT_MS() - tcp_connect_time;
        if (sock_id >= 0) {
            http_connect_time = GET_CURRENT_MS() - http_connect_time;
            NET_TOOL_DEBUG_PRINT("http_connect_time = %d",http_connect_time);
            *time = http_connect_time;
            lwip_close(sock_id);
            return TOOL_SUCCESS;
        } else {
            return HTTP_CONNECT_FAIL;
        }
    } else {
        return WIFI_STATUS_ERROR;
    }
}

int wifi_status_query(wifi_status_resp_t *wifi_status_resp)
{
    if (wifi_status_resp == NULL) {
        return PARAMETER_ERROR;
    }

    BWIFI_STATUS_T status;
    BWIFI_SOFTAP_STATUS_T softap_status;
    wifi_status_resp->bluetooth_status = 0;
    wifi_status_resp->cur_rx_rate = 0;
    wifi_status_resp->cur_tx_rate = 0;
    wifi_status_resp->rssi = 0;
    wifi_status_resp->rx_cnt = 0;
    wifi_status_resp->rx_leak = 0;
    wifi_status_resp->tx_fail_cnt = 0;
    wifi_status_resp->tx_per = 0;
    wifi_status_resp->tx_retry_cnt = 0;
    wifi_status_resp->tx_succ_cnt = 0;
    wifi_status_resp->wifi_status = 0;
    status = bwifi_get_current_status();
    softap_status = bwifi_get_softap_status();
    if ((status < BWIFI_STATUS_CONNECTED) && (softap_status != BWIFI_SOFTAP_STATUS_ON)) {
        wifi_status_resp->wifi_status = status;
        return TOOL_SUCCESS;
    }

    double pta, pta_w, pta_b;
    char epta_trans[10] = {"\0"};
    char pta_b_str[10] = {"\0"};
    pta_b = 1;
    pta = bwifi_get_epta_ratio();
    if (pta == 1) {
        wifi_status_resp->bluetooth_status = 0;
        strcpy(epta_trans, "100/0");
    } else if (pta == 0) {
        wifi_status_resp->bluetooth_status = 1;
        strcpy(epta_trans, "0/100");
    } else {
        for(pta_w = 99; pta_w >=0; pta_w--) {
            if (pta_b<=99) {
                if (fabs(pta_w/pta_b - pta) < (double)0.001) {
                    NET_TOOL_DEBUG_PRINT("%s, %d, pta_w %f, pta_b %f, re = %f - pta =  %f",__FUNCTION__, __LINE__, pta_w, pta_b, pta_w/pta_b, fabs(pta_w/pta_b - pta));
                    itoa((int)pta_w, epta_trans, 10);
                    strcat(epta_trans,"/");
                    strcat(epta_trans,itoa((int)pta_b, pta_b_str, 10));
                    NET_TOOL_DEBUG_PRINT("%s, %d, %s",__FUNCTION__, __LINE__, epta_trans);
                    break;
                }
                pta_b++;
            }
        }
        wifi_status_resp->bluetooth_status = 1;
    }

    strcpy(wifi_status_resp->epta, epta_trans);
    wifi_status_resp->rssi = bwifi_get_current_rssi();
    struct bwifi_trans_stat get_stat;
    bwifi_trans_stat_get(&get_stat, 0);
    wifi_status_resp->rx_cnt = get_stat.rx_cnt;
    wifi_status_resp->rx_leak = get_stat.rx_leak;
    wifi_status_resp->tx_fail_cnt = get_stat.tx_fail_cnt;
    wifi_status_resp->tx_per = (float)get_stat.tx_fail_cnt/(get_stat.tx_succ_cnt + get_stat.tx_fail_cnt);
    wifi_status_resp->tx_retry_cnt = get_stat.tx_retry_cnt;
    wifi_status_resp->tx_succ_cnt = get_stat.tx_succ_cnt;
    wifi_status_resp->cur_tx_rate = get_stat.txbps;
    wifi_status_resp->cur_rx_rate = get_stat.rxbps;
    wifi_status_resp->wifi_status = status;

    return TOOL_SUCCESS;
}

int wifi_tcpdump_enable(wifi_tcpdump_callback cb)
{
    bwifi_reg_tcpdump_handler(cb);
    return 0;
}

int wifi_tcpdump_disable()
{
    bwifi_unreg_tcpdump_handler();
    return 0;
}

#define LOG_BUF_SIZE 512
char log_buf[LOG_BUF_SIZE];
trace_hook_callback g_cb_log_trace;

osMessageQDef(mid_MsgQueue, 16, msg_data_t*);
osMessageQId  mid_MsgQueue;

osMutexDef (Mutexread);
osMutexId read_mutex;

#if 0 //log hook callback test
static int hook_trace(const char *tag, const char *fmt, uint32_t len)
{
    if((fmt == NULL) || (len == 0)) {
        return 0;
    }
    msg_data_t temp_data;
    memcpy(temp_data.data, fmt, len-1);
    temp_data.data_len = len-1;
    osMessagePut(mid_MsgQueue, (uint32_t)&temp_data, osWaitForever);
    return 0;
}


static int do_trace_hook_test_disable()
{
    hal_trace_unregister_hook(hook_trace);
    osMutexWait(read_mutex, osWaitForever);
    g_cb_log_trace(log_buf, 0);
    osMutexRelease(read_mutex);
    return 0;
}

void Thread_Log_MsgQueue(void *argument)
{
    int log_size = 0;
    osEvent evt;
    msg_data_t* temp_data = malloc(sizeof(msg_data_t));

    TRACE(0, "Thread_MsgQueue start");
    while(1)
    {
        memset(temp_data->data, 0, 512);
        evt = osMessageGet(mid_MsgQueue, 1000);
        if (evt.status == osEventMessage) {
            temp_data = (msg_data_t*)evt.value.p;
            log_size += temp_data->data_len;
            if (log_size >= LOG_BUF_SIZE){
                TRACE(0, "LOG buf full");
                osMutexRelease(read_mutex);
                do_trace_hook_test_disable();
                break;
            }
            memcpy(log_buf ,temp_data->data, temp_data->data_len);
            log_buf[log_size] = '\0';
        } else {
            TRACE(0, "LOG buf empty");
            osMutexRelease(read_mutex);
        }
    }
}

int Init_MsgQueue(void)
{
    osThreadId tid_Thread_MsgQueue;
    read_mutex = osMutexCreate (osMutex (Mutexread));
    mid_MsgQueue = osMessageCreate(osMessageQ(mid_MsgQueue), NULL);
    if (mid_MsgQueue == NULL) {
        TRACE(0, "MessageQueue create fail");
        return -1;
    }

    osThreadDef_t thread_def = {0};
    thread_def.pthread = (os_pthread)Thread_Log_MsgQueue;
    thread_def.attr.name = "thread_log";
    thread_def.attr.stack_size = 3000;
    thread_def.attr.priority = osPriorityAboveNormal;
    tid_Thread_MsgQueue = osThreadCreate(&thread_def, NULL);
    if (!tid_Thread_MsgQueue) {
        NET_TOOL_DEBUG_PRINT("create log thread failed\r\n");
        return THREAD_CREATE_ERROR;
    } else {
        NET_TOOL_DEBUG_PRINT("create log thread succee\r\n");
    }

    return 0;
}

void wifi_printf_log(unsigned char *log_buf, int len)
{
    TRACE(0, "**************show recv log*************");
    TRACE(1, "%s", log_buf);
    TRACE(0, "**************     end     *************");
}


static int do_trace_hook_test_enable(trace_hook_callback cb)
{
    Init_MsgQueue();
    hal_trace_register_hook(hook_trace);
    g_cb_log_trace = cb;
    return 0;
}
#endif

int wifi_upload_query(char *url, const char* src, updown_callback cb)
{
    return 0;
}

int wifi_download_query(char *url, const char* src, updown_callback cb)
{
    return 0;
}

void wifi_printf_tcp(unsigned char *buf, int len)
{
    for(int num = 0; num < len; num++) {
        if (num % 16 == 0)
            printf("%04x   ", num);
        printf("%02X ", *(buf + num));
        if((num + 1) % 16 == 0)
            printf("\n");
        if(num == len - 1)
            printf("\n");
    }
}


int bes_net_tool_test(void)
{
    self_test = 1;
#if 0 //log hook callback test
    do_trace_hook_test_enable(wifi_printf_log);
    osDelay(10000);
    do_trace_hook_test_disable();
#endif

#if 0 //tcp_dump_test
    wifi_tcpdump_enable(wifi_printf_tcp);
#endif

    int ret = 0;
    int result_status = 0;
#if 0 //connect test wifi
    ret = bwifi_scan();
    if (ret < 0) {
        NET_TOOL_DEBUG_PRINT("scan fail, ret:%d\n", ret);
    }
    ret = bwifi_connect_to_ssid("huky_test_l", NULL, 0, 0, NULL);
    if (ret) {
        NET_TOOL_DEBUG_PRINT("connect fail, ret:%d\n", ret);
    }
    osDelay(10000);//wait dhcp
#endif

#if 1    // ping query test
    ping_query_t ping_twoquery;
    struct ping_ctx *ctxtwo = NULL;
    ctxtwo = malloc(sizeof(struct ping_ctx));
    ctxtwo->ping_over_callback = ping_result_deal;
    strcpy(ping_twoquery.url, "www.baidu.com");
    ping_twoquery.count = 5;
    ping_twoquery.timeout = 1000;
    ret = wifi_ping_query(&ping_twoquery, ctxtwo);
    if(ret != 0) {
        NET_TOOL_DEBUG_PRINT("error,%s,%d,error_code = %d\n",__FUNCTION__,__LINE__,ret);
    }
#if 0 //mutil ping test not support in liteos_m, if open two ping stream will block. Todo: need to trace
    ping_query_t ping_query;
    struct ping_ctx *ctx = NULL;
    ctx = malloc(sizeof(struct ping_ctx));
    ctx->ping_over_callback = ping_result_deal;
    strcpy(ping_query.url, "www.bilibili.com");
    ping_query.count = 10;
    ping_query.timeout = 1000;
    ret = wifi_ping_query(&ping_query, ctx);
    if(ret != 0) {
        NET_TOOL_DEBUG_PRINT("error,%s,%d,error_code = %d\n",__FUNCTION__,__LINE__,ret);
    }
#endif // mutil ping test
#endif

#if 1    // dns query test
    dns_query_t dns_query;
    dns_resp_t dns_resp;
    strcpy(dns_query.domain, "www.baidu.com");
    dns_query.timeout = -1;

    if(wifi_dns_query(&dns_query, &dns_resp) != 0) {
        NET_TOOL_DEBUG_PRINT("error,%s,%d,error_code = %d\n",__FUNCTION__,__LINE__,dns_resp.error_code);
    } else {
        NET_TOOL_DEBUG_PRINT("success,ip = %s,\n \
                    time_consuming = %d,\n \
                    error_code = %d\n", \
                    dns_resp.ip, dns_resp.time_consuming, dns_resp.error_code);
    }
#endif

#if 1    // wifi_http_connect_test
    char url[256];
    strcpy(url, "www.baidu.com");
    int time = 0;
    conn_resp_t *conn_resp = malloc(sizeof(conn_resp_t));
    result_status = wifi_http_connect_query(url, &time, conn_resp);
    if(result_status != 0) {
        NET_TOOL_DEBUG_PRINT("error,%s,%d,error_code = %d\n",__FUNCTION__,__LINE__,result_status);
    } else {
        NET_TOOL_DEBUG_PRINT("success,time = %d, ssl_time = %d, dns_time = %d, http_time = %d\n", \
                              time, conn_resp->ssl_time, conn_resp->dns_time, conn_resp->tcp_time);
    }
#endif

#if 1    // wifi_status_query_test
    wifi_status_resp_t *wifi_status_resp = malloc(sizeof(wifi_status_resp_t));
    result_status = wifi_status_query(wifi_status_resp);
    if(result_status!= 0) {
        NET_TOOL_DEBUG_PRINT("error,%s,%d,error_code = %d\n",__FUNCTION__,__LINE__,result_status);
    } else {
        NET_TOOL_DEBUG_PRINT("success,tx_succ_cnt = %d,tx_fail_cnt = %d,tx_retry_cnt = %d,\n \
                             rx_cnt = %d, tx_per = %f, wifi_status = %d, rssi = %d, cur_tx_rate = %d,\n \
                             cur_rx_rate = %d, rx_leak = %d, bluetooth_status = %d,epta = %s\n", \
                             wifi_status_resp->tx_succ_cnt, wifi_status_resp->tx_fail_cnt, wifi_status_resp->tx_retry_cnt, \
                             wifi_status_resp->rx_cnt, wifi_status_resp->tx_per, wifi_status_resp->wifi_status, \
                             wifi_status_resp->rssi, wifi_status_resp->cur_tx_rate, wifi_status_resp->cur_rx_rate, \
                             wifi_status_resp->rx_leak, wifi_status_resp->bluetooth_status, wifi_status_resp->epta);
    }
#endif
    return 0;
}
