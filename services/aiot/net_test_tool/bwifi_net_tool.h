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

#if LWIP_ETHERNETIF || LWIP_SUPPORT
#include "lwip/ip_addr.h"
#include "lwip/netif.h"
#endif

#include "lwip/sockets.h"

#ifdef  __cplusplus
extern "C"
{
#endif

/* BES net detection tools */

/*Struct or func for debug*/
#define NET_TOOL_DEBUG 1

#define NET_TOOL_DEBUG_PRINT(fmt, ...)  \
    do                                  \
    {                                   \
        if (NET_TOOL_DEBUG == 1)        \
        {                               \
            printf(fmt, ##__VA_ARGS__); \
        }                               \
    } while (0)

/* Struct for ping query*/
typedef struct ping_query_t {
    char url[128];
    int count;// ping number
    int timeout;
} ping_query_t;

typedef struct ping_resp_t {
    double ping_delay_avg;
    int ping_delay_max;
    int ping_delay_min;
    double ping_qui_avg;// avg rtt
    int ping_count;
    int ping_lost_cnt;
    int error_code;// ping error code
} ping_resp_t;

enum error_code {
    TOOL_SUCCESS,
    PARAMETER_ERROR,
    MEM_MALLOC_ERROR,
    THREAD_CREATE_ERROR,
    WIFI_STATUS_ERROR,
    PING_DNS_FAIL,
    PING_LOST,
    PING_TOTAL_LOST,
    HTTP_CONNECT_FAIL,
};

/* private */
#define BUFSIZE 1500
struct ping_ctx
{
    uint32_t interval, total_count, reply_count, echo_level, lost_count, time, error_code;
    uint16_t data_size, seqno;
    char url[128];
    struct sockaddr_in addr;
    osTimerId timerId;
    osThreadId threadId;
    int sockfd, p_once, p_last, p_all_time, p_all_qui, p_max, p_min;
    double p_avg, p_qui_avg;
    char txbuf[BUFSIZE];
    char rxbuf[BUFSIZE];
    void (*ping_over_callback)(ping_resp_t *result);
    osSemaphoreId ping_semaphore;
    osSemaphoreId ping_wait_semaphore;
    volatile bool processing;
};

/*Struct for address resolution*/
typedef struct dns_query_t {
    char domain[256];//to be parsed url
    int timeout;//Timeout period, -1 default
} dns_query_t;

typedef struct dns_resp_t {
    char ip[17];//analysis result
    int time_consuming;//dns Parsing time
    int error_code;//dns parsing error code
} dns_resp_t;

/*Struct for query lwip send and receive status */
typedef struct lwip_resp_t {
    uint64_t rx_bytes;
    uint64_t rx_packets;
    uint64_t tx_bytes;
    uint64_t tx_packets;
    uint64_t tx_retry_packets;//tx retry packets
    uint64_t tx_rst_packets;//tx reset packet count
    uint64_t rx_err_packets;//err packets
    uint64_t rx_rst_packets;//rst
    uint64_t rx_tcp_bytes;
    uint64_t rx_tcp_packets;
    uint64_t rx_tcp_err_packets;//err packets
    uint64_t rx_tcp_rst_packets;//
    uint64_t rx_udp_bytes;
    uint64_t rx_udp_packets;
    uint64_t rx_udp_err_packets;//err packets
    uint64_t rx_udp_rst_packets;//rst
    //uint64_t rx_other_bytes;
    //uint64_t rx_other_packets;
    uint64_t tx_tcp_bytes;
    uint64_t tx_tcp_packets;
    uint64_t tx_tcp_retry_packets;
    uint64_t tx_tcp_rst_packets;
    uint64_t tx_udp_bytes;
    uint64_t tx_udp_packets;
    uint64_t tx_udp_retry_packets;
    uint64_t tx_ucp_rst_packets;
    //uint64_t tx_other_bytes;
    //uint64_t tx_other_packets;
    uint64_t attemptFails;//number of connection failures
    uint64_t estabResets;//Reset times of connection
    uint64_t currEstab;//tcp linking number
    uint64_t rto_max;
    uint64_t rto_min;
    uint64_t rto_now;
    uint64_t tcp_rto_timout_cnt; //rtos number of timeouts
 } lwip_resp_t;

 /*Struct for get underlying network status*/
typedef struct wifi_status_resp_t {
    uint32_t tx_succ_cnt;
    uint32_t tx_fail_cnt;
    uint32_t tx_retry_cnt;
    uint32_t rx_leak;
    uint32_t rx_cnt;
    int wifi_status;
    int rssi;
    uint32_t cur_tx_rate;
    uint32_t cur_rx_rate;
    int bluetooth_status;
    double tx_per;//current tx_per
    char epta[10];//wifi/bluetooth tick ratio
} wifi_status_resp_t;

/*Struct for query the time spent a tcp connection */
typedef struct conn_resp_t {
    int ssl_time;
    int dns_time;
    int tcp_time;
} conn_resp_t;

/*Struct and sth for log upload/download */
typedef struct msg_data{
    char data[512];
    int data_len;
} msg_data_t;

/**
* @brief        query ping status
* @param[in]    ping_query_t    struct parameter of query request.
* @param[out]    ping_resp_t        struct parameter of query result.
* @retval  error_code return, 0 in case of success. not 0 if an unspecific error occurred.
*/
int wifi_ping_query(ping_query_t *ping_query, struct ping_ctx *ctx);

/**
* @brief        query dns resolution status
* @param[in]    dns_query_t    struct parameter of query parameter.
* @param[out]    dns_resp_t    struct parameter of query result.
* @retval  error_code return, 0 in case of success. not 0 in case of fail and returned an error code.
*/
int wifi_dns_query(dns_query_t * dns_query, dns_resp_t *dns_resp );

/**
* @brief        query lwip status
* @param[out]    lwip_resp_t    struct parameter of query result.
* @retval  error_code return, 0 in case of success. not 0 in case of fail .
*/
int wifi_lwip_query(lwip_resp_t *lwip_resp);

/**
* @brief        time spent querying a tcp connection: includes the total time spent on ssl/dns/tcp
* @param[in]    url.
* @param[out]    time    total time ms.
* @retval  error_code return, 0 in case of success. not 0 in case of fail.
*/
int wifi_http_connect_query(char *url, int *time, conn_resp_t *conn_resp);

/**
* @brief        query underlying wifi status
* @param[out]    wifi_status_resp_t        struct parameter of query result.
* @retval  error_code return, 0 in case of success. not 0 in case of fail.
*/
int wifi_status_query(wifi_status_resp_t *wifi_status_resp);

/*Callback function for upper-level module registers tcpdump functionality with lwip*/
typedef void (*wifi_tcpdump_callback)(unsigned char *buf, int len);

/**
* @brief        enables tcpdump function receiving lwip tcp packets and the upper layer receives lwip tcp after processing
* @param[out]    wifi_tcpdump_callback        callback function parameter of return data.
* @retval  error_code return, 0 in case of success. not 0 in case of fail.
*/
int wifi_tcpdump_enable(wifi_tcpdump_callback cb);

/**
* @brief        Disable the tcpdump function
* @retval  error_code return, 0 in case of success. not 0 in case of fail.
*/
int wifi_tcpdump_disable();

/*Callback function for upper-level module registers http up_download function*/
typedef void (*updown_callback)(char *buf, int len);
typedef void (*trace_hook_callback)(char *buf, int len);
/**
* @brief        upload or download
* @param[in]    url        remote server, src        resource.
* @param[out]    callback        sendtatus callbacks.
* @retval  error_code return, 0 in case of success. not 0 in case of fail.
*/
int wifi_upload_query(char *url, const char* src, updown_callback cb);
int wifi_download_query(char *url, const char* src, updown_callback cb);
/*Callback returns the upload or download success or failure status, at which point the elapsed time can be calculated.*/


/**
 * @brief        test program of bes net tool
*/
int bes_net_tool_test(void);
