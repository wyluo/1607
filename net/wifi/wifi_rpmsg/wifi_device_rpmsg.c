/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "bwifi_hal.h"
#include "hal_bootmode.h"
#include "net_system.h"
#include "net_memory.h"
#include "net_misc.h"
#if (WIFI_STACK_VER == 2)
#include "net_al.h"
#endif
#include "net_debug.h"
#include "rtos_rpmsg_msg.h"
#include "rpmsg_device_adapter.h"
#if defined(WIFI_BT_COEX_SERVICE)
#include "coex_service_main.h"
#endif

#ifdef LWIP_HOOK_FILENAME
#include LWIP_HOOK_FILENAME
#endif

#define IF_SEND_TMO             (5*1000)
#define GET_BUF_LOOP_PERIOD     (100)

/* The last RPMSG_LOCAL_RETU_LEN bytes is assumed to hold the
 * return value of the remote function's.
 */
#define SCAN_RSP_BUF_LEN        (WIFI_MAX_BSS_COUNT*64)
#define P2P_RSP_BUF_LEN         (4096)
#define LARGE_RSP_BUF_LEN       (1024)
#define NORMAL_RSP_BUF_LEN      (256)
#define ERR_RSP_BUF_LEN         (16)

#define RESPONSE_HEAD_LEN       (RPMSG_LOCAL_RETU_LEN + RPMSG_LOCAL_RESP_LEN + RPMSG_TOTAL_HDR_LEN)

#define WIFI_MGMT_ASSERT(a,b,c,d)   ASSERT((RESPONSE_HEAD_LEN + b) <= c, \
                                           "msg:%d,rsp_len:%d, rsp_buf_len:%d, \
                                            param:0x%x", a, b, c, d)

static struct netif *rpmsg_netif[WIFI_IF_MAX] = {0};

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
#if (WIFI_STACK_VER == 1)
static void rpmsg_device_get_one_netbuf(void **buf_src, uint8_t **buf, uint32_t size)
{
    uint8_t **tx_buf = NULL;
    *buf_src = NULL;
    *buf = NULL;

    tx_buf = (uint8_t **)BWIFI_HAL_API_CALL(get_send_buf);
    if (tx_buf == NULL) {
        RPMSG_DEVICE_TRACE(0, "netbuf alloc failed");
        return;
    }

    *buf_src = tx_buf;
    *buf = *tx_buf;

     //RPMSG_DEVICE_TRACE(0, "%s, *buf_src:%p, *buf:%p", __func__, *buf_src, *buf);
}
#else
static void rpmsg_device_get_one_netbuf(void **buf_src, uint8_t **buf, uint32_t size)
{
#ifndef WIFI_RPMSG_DEVICE_TX_PREALLOC
    static uint32_t get_loop = 0;
#endif
    net_buf_tx_t *p_out = NULL;

    *buf_src = NULL;
    *buf = NULL;

#ifdef WIFI_RPMSG_DEVICE_TX_PREALLOC
    p_out = NETBUF_TX_ALLOC(size);
    if (p_out == NULL) {
        RPMSG_DEVICE_TRACE(0, "netbuf alloc failed, no free buffers");
    } else {
        *buf_src = p_out;
        *buf = ADDR_CPU_TO_DEV((uint8_t *)((uint32_t)NETBUF_PAYLOAD(p_out)));
    }
#elif (NET_TX_HEAP_LIMIT > 0)
    if (net_get_free_heap_size() >= NET_TX_HEAP_LIMIT) {
        p_out = NETBUF_TX_ALLOC(size);
        if (p_out == NULL) {
            RPMSG_DEVICE_TRACE(0, "Free heap size:%d, tx limit:%d",
                               net_get_free_heap_size(), NET_TX_HEAP_LIMIT);
        } else {
            *buf_src = p_out;
            *buf = ADDR_CPU_TO_DEV((uint8_t *)((uint32_t)NETBUF_PAYLOAD(p_out)));
        }
    } else {
        if (get_loop++ % GET_BUF_LOOP_PERIOD == 0) {
            RPMSG_DEVICE_TRACE(0, "Free heap size:%d, tx limit:%d, loop:%u",
                               net_get_free_heap_size(), NET_TX_HEAP_LIMIT, get_loop);
        }
    }
#else
    if (NETBUF_MEM_USED < NETBUF_TX_THRESHOLD) {
        p_out = NETBUF_TX_ALLOC(size);
        if (p_out == NULL) {
            RPMSG_DEVICE_TRACE(0, "netbuf alloc failed, mem_used:%d, thd:%d, size:%d!",
                               NETBUF_MEM_USED, NETBUF_TX_THRESHOLD, LWIP_MEM_SIZE);
        } else {
            *buf_src = p_out;
            *buf = ADDR_CPU_TO_DEV((uint8_t *)((uint32_t)NETBUF_PAYLOAD(p_out)));
        }
    } else {
        if (get_loop++ % GET_BUF_LOOP_PERIOD == 0) {
            RPMSG_DEVICE_TRACE(0, "NETBUF_TX_THRESHOLD mem_used:%d, thd:%d, size:%d, loop:%u",
                               NETBUF_MEM_USED, NETBUF_TX_THRESHOLD, LWIP_MEM_SIZE, get_loop);
        }
    }
#endif
     //RPMSG_DEVICE_TRACE(0, "%s, *buf_src:%p, *buf:%p", __func__, (net_buf_tx_t *)(*buf_src), (uint8_t *)(*buf));
}
#endif //WIFI_STACK_VER
#endif //CONFIG_BES_WIFI_RPMSG_ZERO_COPY

#if (WIFI_STACK_VER == 2)
static int rpmsg_device_send_one_netbuf(struct netif *netif, net_buf_tx_t *p)
{
    /* send the packet */
    return net_if_send(netif, p);
}

static void rpmsg_device_free_one_netbuf(net_buf_tx_t *p)
{
    if (p) {
        NETBUF_FREE(p);
    }
}
#endif

static struct netif *rpmsg_wifi_get_netif(BWIFI_INTF_TYPE_T type)
{
    struct get_net_if cmd;

    cmd.hdr.cmd_id = GET_NET_IF | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.type = type;
    cmd.net_if = NULL;
    BWIFI_HAL_API_CALL(ext_vendor_cmd, &cmd.hdr);

    return cmd.net_if;
}

static int rpmsg_device_evt_input(BWIFI_SYSTEM_EVENT_T *event)
{
    int len, ret;
    uint8_t *event_info = NULL;
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;

    if (event->event_id == EVENT_STAMODE_DISCONNECTED ||
        event->event_id == EVENT_STAMODE_CONNECTED) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        RPMSG_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    }

    len = sizeof(BWIFI_SYSTEM_EVENT_T);

    event_info = net_malloc(len + RPMSG_TOTAL_HDR_LEN);
    if (!event_info) {
        RPMSG_DEVICE_TRACE(0, "malloc event_info failed!");
        return -1;
    }

    memcpy(event_info + RPMSG_TOTAL_HDR_LEN, event, len);

    ctrl_hdr = (struct rpmsg_ctrl_header *)event_info;
    data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill(IF_RMPSG_MGMT_EVENT_UPLOAD, len, data_hdr, event_info);

    ret = rpmsg_device_send_mgmt_to_peer(ctrl_hdr, true);

    net_free(event_info);

    return ret;
}

#if defined(WIFI_RPMSG_DEVICE_TX_PREALLOC) || defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
/* Thread signals for rpmsg_device_tx thread
 * *_NOTIFY: host to slave
 * *_IND: slave to host
 * No mark: Internal notifications of the host
 */
#define RPMSG_DEVICE_SIGNAL_TX_DONE_IND       (1 << 0)
#define RPMSG_DEVICE_SIGNAL_RX_DATA_IND       (1 << 1)

struct qlist rpmsg_device_rx_list, rpmsg_device_free_tx_list;
static osThreadId_t rpmsg_device_tx_tid = NULL;
static const osThreadAttr_t rpmsg_device_tx_attr = {
    .stack_size = 2048,
    .priority = osPriorityHigh,
    .name = "rpmsg_device_tx",
};
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
SRAM_BSS_LOC static struct rpmsg_device_tx_header rpmsg_device_tx_hdr;
#endif

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
static void rpmsg_device_notify_tx_done(uint8_t devnum, uint32_t tx_pkt)
{
    int ret;
    uint8_t hdr[RPMSG_TOTAL_HDR_LEN];
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;

    ctrl_hdr = (struct rpmsg_ctrl_header *)hdr;
    data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill(devnum,
                           0, /* Indicate the txdone notification */
                           data_hdr,
                           NULL);
    data_hdr->payload_addr = tx_pkt;

    ret = rpmsg_send_to_peer(devnum, (uint8_t *)ctrl_hdr, RPMSG_TOTAL_HDR_LEN, IF_SEND_TMO);
    if(ret) {
        TRACE(0, "send data to rpmsg host failed!, ret:%d", ret);
    } else {
        wait_host_data_recv_done();
    }
}
#endif

static int rpmsg_device_get_tx_list(struct qlist *rpmsg_tx_list)
{
    uint32_t __lock;
#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
    int remain_cnt = 0;

    /* Merge a certain quantity from the rx-list and free-tx-list */
    list_queue_init(rpmsg_tx_list);
    __lock = int_lock();
    list_queue_extract(rpmsg_tx_list, &rpmsg_device_free_tx_list,
                       RPMSG_IF_DEVICE_AGGR_TX_CNT_MAX);

    remain_cnt = RPMSG_IF_DEVICE_AGGR_TX_CNT_MAX - rpmsg_tx_list->qlen;
    if (remain_cnt > 0) {
        list_queue_extract(rpmsg_tx_list, &rpmsg_device_rx_list,
                           remain_cnt);
    }
    int_unlock(__lock);
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
    /* Merge the the rx-list and free-tx-list */
    list_queue_init(rpmsg_tx_list);
    __lock = int_lock();
    list_queue_move_all(rpmsg_tx_list, &rpmsg_device_free_tx_list);
    list_queue_concat(rpmsg_tx_list, &rpmsg_device_rx_list);
    int_unlock(__lock);
#endif

    return rpmsg_tx_list->qlen;
}

static void rpmsg_device_aggr_tx(struct qlist *rpmsg_tx_list)
{
    net_buf_tx_t *buf = NULL;
    uint8_t devnum = 0;
    uint32_t tx_pkt = 0;
#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
    int ret = 0;
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)&rpmsg_device_tx_hdr.ctrl_hdr;
    struct rpmsg_data_header *data_hdr = NULL;
    uint16_t hdr_len = 0;
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
    uint32_t *pkt_ptr = NULL;
#endif

    /* Construct the rpmsg header */
    while ((buf = (net_buf_tx_t *)list_queue_pop_front(rpmsg_tx_list))) {
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
        data_hdr = (struct rpmsg_data_header *)(rpmsg_device_tx_hdr.data_hdr + hdr_len);

        if (buf->flags & NET_BUF_FLAGS_NOTIFY_FREE) { // tx done notification
            buf->flags &= ~NET_BUF_FLAGS_NOTIFY_FREE;
            devnum = buf->devnum;
            tx_pkt = (uint32_t)buf->iob_ap;

            /* Free local iob */
            NETBUF_FREE(buf);

            rpmsg_data_header_fill(devnum,
                                   0, /* Indicate the txdone notification */
                                   data_hdr,
                                   NULL);
            data_hdr->payload_addr = tx_pkt;
        } else { // rx data
            DEBUGASSERT(!(buf->flags & NET_BUF_FLAGS_TX) &&
                        !(buf->flags & NET_BUF_FLAGS_REUSED));
            rpmsg_data_header_fill(buf->devnum,
                                   buf->data_len,
                                   data_hdr,
                                   (uint8_t *)buf);
        }

        hdr_len += RPMSG_DATA_HEADER_LEN;
#else
        DEBUGASSERT(buf->flags & NET_BUF_FLAGS_NOTIFY_FREE);
        buf->flags &= ~NET_BUF_FLAGS_NOTIFY_FREE;
        devnum = buf->devnum;

#ifdef WIFI_RPMSG_DEVICE_TX_PREALLOC
        pkt_ptr = (uint32_t *)RPMSG_BUF_OFFSET(buf, RPMSG_IF_APC1_PKT_PTR_OFT_TO_TAIL);
        tx_pkt = *pkt_ptr;
#endif

        NETBUF_FREE(buf);

#ifdef WIFI_RPMSG_DEVICE_TX_PREALLOC
        rpmsg_rx_realloc_when_tx_done();
#endif
        rpmsg_device_notify_tx_done(devnum, tx_pkt);
#endif
    }

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    /* When the aggregate total header length is greater than 0, send it */
    if (hdr_len > 0) {
        rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, hdr_len);
        ret = rpmsg_send_to_peer(0, (uint8_t *)&rpmsg_device_tx_hdr, RPMSG_CTRL_HDR_LEN + hdr_len, IF_SEND_TMO);
        if (ret) {
            TRACE(0, "%s,Error! Send rpmsg data failed.ret:%d", __func__, ret);
        } else {
            wait_host_data_recv_done();
        }
    }
#endif
}

static void rpmsg_device_tx_process(void)
{
    struct qlist rpmsg_tx_list;

    /* Aggregate sending data */
    while (rpmsg_device_get_tx_list(&rpmsg_tx_list) > 0) {
        rpmsg_device_aggr_tx(&rpmsg_tx_list);
    }
}

static void rpmsg_device_tx_thread(void *argument)
{
    osEvent evt;

    for(;;) {
        evt = osSignalWait(0, osWaitForever);
        if (evt.status == osEventSignal) {
            if ((evt.value.signals & RPMSG_DEVICE_SIGNAL_TX_DONE_IND) ||
                (evt.value.signals & RPMSG_DEVICE_SIGNAL_RX_DATA_IND)) {
                rpmsg_device_tx_process();
            }
        }
    }
}

void rpmsg_device_async_notify_tx_done(net_buf_tx_t *buf)
{
    uint32_t __lock;

    __lock = int_lock();
    list_queue_push_back(&rpmsg_device_free_tx_list, (struct qlist_hdr *)buf);
    int_unlock(__lock);

    osSignalSet(rpmsg_device_tx_tid, RPMSG_DEVICE_SIGNAL_TX_DONE_IND);
}

static void rpmsg_device_async_notify_rx_data(net_buf_tx_t *buf)
{
    uint32_t __lock;

    __lock = int_lock();
    list_queue_push_back(&rpmsg_device_rx_list, (struct qlist_hdr *)buf);
    int_unlock(__lock);

    osSignalSet(rpmsg_device_tx_tid, RPMSG_DEVICE_SIGNAL_RX_DATA_IND);
}

static void rpmsg_device_async_tx_init(void)
{
    list_queue_init(&rpmsg_device_rx_list);
    list_queue_init(&rpmsg_device_free_tx_list);

    if (rpmsg_device_tx_tid == NULL) {
        rpmsg_device_tx_tid = osThreadNew(rpmsg_device_tx_thread, NULL, &rpmsg_device_tx_attr);
    }
    DEBUGASSERT(rpmsg_device_tx_tid);
}
#endif

#if (WIFI_STACK_VER == 2)
err_t rpmsg_device_eth_input(net_buf_rx_t *p, struct netif *inp)
{
    enum IF_RMPSG_MSG_TYPE msg;
    int ret = 0;
#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    uint8_t hdr[RPMSG_TOTAL_HDR_LEN];
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;
#endif

    (inp == rpmsg_netif[WIFI_IF_STATION]) ? (msg = IF_RMPSG_DEV_STATION) :
    ((inp == rpmsg_netif[WIFI_IF_SOFTAP]) ? (msg = IF_RMPSG_DEV_SOFTAP) : (msg = IF_RMPSG_DEV_P2P));

    //RPMSG_DEVICE_TRACE(0, "%s %d msg:%d, buf:%p, len:%d", __func__, __LINE__, msg, NETBUF_PAYLOAD(p), NETBUF_PAYLOAD_LEN(p));

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    NETBUF_RX_INIT(p);
    p->devnum = msg;

    rpmsg_device_async_notify_rx_data(p);
#else
    // wifi adapter
    ctrl_hdr = (struct rpmsg_ctrl_header *)hdr;
    data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill(msg, NETBUF_PAYLOAD_LEN(p), data_hdr, (uint8_t *)NETBUF_PAYLOAD(p));

    ret = rpmsg_send_to_peer(msg, (uint8_t *)ctrl_hdr, RPMSG_TOTAL_HDR_LEN, IF_SEND_TMO);
    if (ret) {
        RPMSG_DEVICE_TRACE(0, "send data to rpmsg host failed!, ret:%d", ret);
    } else {
        wait_host_data_recv_done();
        rpmsg_device_free_one_netbuf(p);
    }
#endif

    return ret;
}
#endif

#if (WIFI_STACK_VER == 1)
void rpmsg_device_eth_input_handler(unsigned char devnum, void *buf, int size)
{
    int ret = 0;
    uint8_t hdr[RPMSG_TOTAL_HDR_LEN];
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)hdr;
    struct rpmsg_data_header *data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);

    // wifi adapter
    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill((enum IF_RMPSG_MSG_TYPE)devnum, size, data_hdr, (uint8_t *)buf);

    ret = rpmsg_send_to_peer((enum IF_RMPSG_MSG_TYPE)devnum, hdr, RPMSG_TOTAL_HDR_LEN, IF_SEND_TMO);
    if (ret) {
        RPMSG_DEVICE_TRACE(0, "send data to rpmsg host failed!, ret:%d", ret);
    } else {
        wait_host_data_recv_done();
    }
}
#endif

#ifdef __SNIFFER_ESHELL__
int rpmsg_device_sniffer_input(const uint8_t *data, uint16_t data_len, int signal)
{
    int ret;
    enum IF_RMPSG_MSG_TYPE msg;
    uint8_t *real_data = NULL;
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;
    real_data = (uint8_t *)net_malloc(data_len + 10);

#error "please fix the rpmsg adapter driver"

    memcpy(real_data, data, data_len);
    sprintf(real_data + data_len, "%d", signal);

    ctrl_hdr = (struct rpmsg_ctrl_header *)real_data;
    data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill(IF_RMPSG_MGMT_SNIFFER, data_len + 10, data_hdr, real_data);

    //RPMSG_DEVICE_TRACE(0, "input %d signal %d",data_len, signal);
    ret = rpmsg_device_send_mgmt_to_peer(ctrl_hdr, true);
    if (ret) {
        RPMSG_DEVICE_TRACE(0, "send sniffer data to rpmsg host failed!, ret:%d", ret);
    }

    net_free(real_data);

    return 0;
}
#endif

void wifi_device_rpmsg_recv_handler(uint8_t msg, void *buf_src, int len)
{
    int ret = 0;

    //RPMSG_DEVICE_TRACE(0, "%s msg:%d, len:%d, buf_src:%p", __func__, msg, len, buf_src);
    if (msg >= IF_RMPSG_DEV_STATION && msg <= IF_RMPSG_DEV_P2P) {
        if (buf_src != NULL) {
#if (WIFI_STACK_VER == 1)
            uint8_t **tx_buf = (uint8_t **)buf_src;
            ret = BWIFI_HAL_API_CALL(data_send, msg, tx_buf, len);
#else
            net_buf_tx_t *p = (net_buf_tx_t *)buf_src;
            struct netif *net_if = rpmsg_netif[msg];
#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
            if (len == 0) { // rx done notify
                rpmsg_device_free_one_netbuf(p);
            } else { // tx or tx reuse rx
                ret = NETBUF_TX_INIT(p, len);
                p->devnum = msg;
                p->flags |= NET_BUF_FLAGS_NOTIFY_FREE;

                if (!ret && net_if)
                    ret = rpmsg_device_send_one_netbuf(net_if, p);
                else
                    rpmsg_device_free_one_netbuf(p);
            }
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
            ret = NETBUF_TX_INIT(p, len);
            p->devnum = msg;
            p->flags |= NET_BUF_FLAGS_NOTIFY_FREE;

            if (!ret && net_if)
                ret = rpmsg_device_send_one_netbuf(net_if, p);
            else
                rpmsg_device_free_one_netbuf(p);
#else
            /* Get real len*/
            NETBUF_TRIM(p, len);

            if (net_if)
                ret = rpmsg_device_send_one_netbuf(net_if, p);

            rpmsg_device_free_one_netbuf(p);
#endif
#endif
        }
    } else if (msg > IF_RMPSG_MGMT_FIRST && msg < IF_RMPSG_MGMT_EVENT_UPLOAD) {
        uint8_t *buf = (uint8_t *)buf_src;
        uint8_t need_reboot = 0;
        uint8_t *response = NULL;
        int rsp_len = RPMSG_LOCAL_RESP_LEN, hd_len, tx_len, rsp_buf_len = 0;
#if defined(PSRAM_ENABLE) && defined(DEFAULT_BSS_IN_PSRAM)
        PSRAM_NC_BSS_LOC static uint8_t response_buf[NORMAL_RSP_BUF_LEN + RESPONSE_HEAD_LEN];
        PSRAM_NC_BSS_LOC static uint8_t err_buf[ERR_RSP_BUF_LEN + RESPONSE_HEAD_LEN];
#else
        SYNC_FLAGS_LOC static uint8_t response_buf[NORMAL_RSP_BUF_LEN + RESPONSE_HEAD_LEN];
        SYNC_FLAGS_LOC static uint8_t err_buf[ERR_RSP_BUF_LEN + RESPONSE_HEAD_LEN];
#endif
        struct rpmsg_ctrl_header *ctrl_hdr = NULL;
        struct rpmsg_data_header *data_hdr = NULL;

        buf = buf + RPMSG_TOTAL_HDR_LEN;

        hd_len = (RPMSG_LOCAL_RESP_LEN + RPMSG_LOCAL_RETU_LEN);

        if (msg == IF_RMPSG_MGMT_GET_SCAN_RES || msg == IF_RMPSG_MGMT_GET_NETWORK ||
            msg == IF_RMPSG_MGMT_STR_CMD || msg == IF_RMPSG_P2P_CMD) {
            if (msg == IF_RMPSG_MGMT_GET_SCAN_RES)
                rsp_buf_len = SCAN_RSP_BUF_LEN + RESPONSE_HEAD_LEN;
            else if (msg == IF_RMPSG_MGMT_GET_NETWORK || msg == IF_RMPSG_MGMT_STR_CMD)
                rsp_buf_len = LARGE_RSP_BUF_LEN + RESPONSE_HEAD_LEN;
            else if (msg == IF_RMPSG_P2P_CMD)
                rsp_buf_len = P2P_RSP_BUF_LEN + RESPONSE_HEAD_LEN;

            response = net_malloc(rsp_buf_len);
            if (response == NULL) {
                uint8_t *resp_err = NULL;

                RPMSG_DEVICE_TRACE(0, "msg:%d alloc response failed!", msg);
                resp_err = err_buf;
                resp_err = resp_err + RPMSG_TOTAL_HDR_LEN;
                /* make a wrong result to avoid semaphore wait timeouts*/
                ret = -1;
                rsp_len = sizeof(int);
                /* fill wifi mgmt resp_err header */
                memcpy(resp_err, &rsp_len, RPMSG_LOCAL_RESP_LEN);
                memcpy(resp_err + RPMSG_LOCAL_RESP_LEN, &ret, RPMSG_LOCAL_RETU_LEN);

                tx_len = hd_len + rsp_len;
                ctrl_hdr = (struct rpmsg_ctrl_header *)err_buf;
                data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
                rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
                rpmsg_data_header_fill(msg, tx_len, data_hdr, err_buf);

                /* Acknowledge the mgmt message to rpmsg host */
                rpmsg_device_send_mgmt_to_peer(ctrl_hdr, true);

                return;
            }
        } else {
            response = response_buf;
            rsp_buf_len = NORMAL_RSP_BUF_LEN + RESPONSE_HEAD_LEN;
        }
        /* reset response buffer */
        memset(response, 0, rsp_buf_len);
        response = response + RPMSG_TOTAL_HDR_LEN;
        switch (msg) {
            case IF_RMPSG_MGMT_ADD_NETWORK: {
                struct bwifi_network_config *config;

                config = (struct bwifi_network_config *)buf;
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
                ret = BWIFI_HAL_API_CALL(add_network, config);
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_MODIFY_NETWORK: {
                struct bwifi_config_item *item;

                item = (struct bwifi_config_item *)buf;
                ret = BWIFI_HAL_API_CALL(modify_network, item);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_CNT_NETWORK: {
                ret = BWIFI_HAL_API_CALL(count_networks);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_NETWORK: {
                int count;
                struct bwifi_network_info *network;

                memcpy(&count, buf, sizeof(int));
                rsp_len = sizeof(struct bwifi_network_info) * count;
                WIFI_MGMT_ASSERT(msg, rsp_len, rsp_buf_len, count);

                network = (struct bwifi_network_info *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_networks, network, count);
            }
            break;

            case IF_RMPSG_MGMT_DEL_NETWORK: {
                struct bwifi_network_config *config;

                if (len == PADDING_LEN && strncmp((char *)buf, PADDING_NULL, len) == 0)
                    config = NULL;
                else
                    config = (struct bwifi_network_config *)buf;
                ret = BWIFI_HAL_API_CALL(del_network, config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_EN_NETWORK: {
                int nid;

                memcpy(&nid, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(enable_network, nid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_DIS_NETWORK: {
                int nid;

                memcpy(&nid, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(disable_network, nid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_SCAN: {
                ret = BWIFI_HAL_API_CALL(start_scan);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_CFG_SCAN: {
                struct cfg_scan {
                    uint8_t ssid[SSID_MAX_LEN];
                    uint8_t ssid_len;
                    uint8_t channels[CHANNEL_2G4_NUM_MAX + CHANNEL_5G_NUM_MAX + 1];
                    uint8_t channels_6g[CHANNEL_6G_NUM_MAX + 1];
                    uint8_t band;
                    uint8_t passive;
                    uint8_t max_probes;
                    uint32_t probe_interval_ms;
                    uint32_t duration_ms;
                };
                struct cfg_scan cfg_scan;
                struct bwifi_scan_config scan_config;
                struct bwifi_ssid ssids;

                memset(&cfg_scan, 0, sizeof(struct cfg_scan));
                cfg_scan = *((struct cfg_scan *)buf);

                /* Only support scan one ssid at the same time. */
                ssids.ssid_len = cfg_scan.ssid_len;
                if (cfg_scan.ssid_len) {
                    memcpy(ssids.ssid, cfg_scan.ssid, cfg_scan.ssid_len);
                    ssids.next = NULL;
                    scan_config.ssids = &ssids;
                } else {
                    scan_config.ssids = NULL;
                }

                if (cfg_scan.channels[0]) {
                    scan_config.channels = cfg_scan.channels;
                } else {
                    scan_config.channels = NULL;
                }

                if (cfg_scan.channels_6g[0]) {
                    scan_config.channels_6g = cfg_scan.channels_6g;
                } else {
                    scan_config.channels_6g = NULL;
                }

                scan_config.band = cfg_scan.band;
                scan_config.passive = cfg_scan.passive;
                scan_config.max_probes = cfg_scan.max_probes;
                scan_config.duration_ms = cfg_scan.duration_ms;

                ret = BWIFI_HAL_API_CALL(config_scan, &scan_config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_SCAN_RES: {
                int count;
                struct bwifi_bss_info *result;

                memcpy(&count, buf, sizeof(int));
                rsp_len = sizeof(struct bwifi_bss_info) * count;
                WIFI_MGMT_ASSERT(msg, rsp_len, rsp_buf_len, count);

                result = (struct bwifi_bss_info *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_scan_result, result, count);
            }
            break;

            case IF_RMPSG_MGMT_FLUSH_SCAN_RES: {
                ret = BWIFI_HAL_API_CALL(flush_scan_result);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_CONN: {
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
                RPMSG_DEVICE_TRACE(0, "connect, sys freq calc: %d\n", net_sysfreq_get());

                ret = BWIFI_HAL_API_CALL(start_connect);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_WPS_WILD_OK: {
                struct bwifi_bss_info *bss;

                bss = (struct bwifi_bss_info *)buf;
                ret = BWIFI_HAL_API_CALL(wps_bss_find, bss);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_WPS_PBC: {
                uint8_t *bssid;

                bssid = (uint8_t *)buf;
                ret = BWIFI_HAL_API_CALL(wps_connect, bssid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_DISC: {
                ret = BWIFI_HAL_API_CALL(disconnect);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_SSID: {
                struct bwifi_ssid *ssid_param;

                ssid_param = (struct bwifi_ssid *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_current_ssid, ssid_param->ssid, &ssid_param->ssid_len);
                rsp_len = sizeof(struct bwifi_ssid);
            }
            break;

            case IF_RMPSG_MGMT_GET_BSSID: {
                uint8_t *bssid;

                bssid = (uint8_t *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_current_bssid, bssid);
                rsp_len = 6;
            }
            break;

            case IF_RMPSG_MGMT_GET_MAC: {
                uint8_t iftype, *addr;

                memcpy(&iftype, buf, sizeof(uint8_t));
                addr = (uint8_t *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_dev_mac, iftype, addr);
                rsp_len = 6;
            }
            break;

            case IF_RMPSG_MGMT_GET_CURR_RATE: {
                ret = BWIFI_HAL_API_CALL(get_current_rate);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_LINKINFO: {
                bwifi_station_linkinfo *info;
                uint8_t addr[ETH_ALEN];
                uint8_t addr_null[ETH_ALEN] = {0};

                memcpy(addr, buf, ETH_ALEN);
                rsp_len = sizeof(bwifi_station_linkinfo);
                WIFI_MGMT_ASSERT(msg, rsp_len, rsp_buf_len, 0);

                info = (bwifi_station_linkinfo *)(response + hd_len);
                if (!memcmp(addr, addr_null, ETH_ALEN))
                    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, NULL, info);
                else
                    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, addr, info);
            }
            break;

            case IF_RMPSG_MGMT_GET_RSSI: {
                ret = BWIFI_HAL_API_CALL(get_current_rssi);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_IFA_ADDR: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint32_t ip[3];

                memcpy(&iftype, &req[3], req[1]);
                memcpy(ip, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(set_ifa_ip, iftype, ip);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_WORK_CHANNEL: {
                uint8_t ch;

                memcpy(&ch, buf, sizeof(uint8_t));
                ret = BWIFI_HAL_API_CALL(work_channel_notify, ch);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_STAT_EN: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t en;
                uint8_t interval_sec;
                memcpy(&en, &req[3], req[1]);
                memcpy(&interval_sec, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(traffic_stat_en, en, interval_sec);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_STAT_GET: {
                uint8_t clear;
                bwifi_trans_stat *stat = (bwifi_trans_stat *)(response + hd_len);

                rsp_len = sizeof(bwifi_trans_stat);
                WIFI_MGMT_ASSERT(msg, rsp_len, rsp_buf_len, 0);

                memcpy(&clear, buf, sizeof(uint8_t));
                ret = BWIFI_HAL_API_CALL(traffic_stat_get, stat, clear);
            }
            break;

            case IF_RMPSG_MGMT_NET_INIT: {
                uint8_t flag;
                /* Register event callback and tcpip data callback */
                BWIFI_HAL_API_CALL(event_cb_set, rpmsg_device_evt_input);
#if (WIFI_STACK_VER == 1)
                BWIFI_HAL_API_CALL(data_recv_cb_set, rpmsg_device_eth_input_handler);
#endif
                memcpy(&flag, buf, sizeof(uint8_t));
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, NET_HIGHEST_FREQ);
                RPMSG_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
                if ((hal_sw_bootmode_get() & HAL_SW_BOOTMODE_TEST_MODE)) {
                    *((uint32_t*)(response + hd_len)) = WIFI_ENTER_RF_TEST_MODE;
                } else {
                    *((uint32_t*)(response + hd_len)) = WIFI_ENTER_NORMAL_MODE;
                }
                ret = BWIFI_HAL_API_CALL(init, flag);
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, HAL_CMU_FREQ_32K);
                RPMSG_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
                #if defined(WIFI_BT_COEX_SERVICE)
                coex_service_init(COEX_SRV_USER_WIFI);
                #endif

                /* Get netif after wifi driver initialization is complete. */
                for (int i = 0; i < WIFI_IF_MAX; i++) {
                    rpmsg_netif[i] = rpmsg_wifi_get_netif(i);
                }

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
                rpmsg_device_data_buf_get_reg(rpmsg_device_get_one_netbuf);
#endif
                rpmsg_data_buff_init();
#if defined(WIFI_RPMSG_DEVICE_TX_PREALLOC) || defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
                rpmsg_device_async_tx_init();
#endif

                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_NET_DEINIT: {
                #if defined(WIFI_BT_COEX_SERVICE)
                coex_service_deinit(COEX_SRV_USER_WIFI);
                #endif
                ret = BWIFI_HAL_API_CALL(deinit, 0);
                rsp_len = sizeof(int);
                for (int i = 0; i < WIFI_IF_MAX; i++) {
                    rpmsg_netif[i] = NULL;
                }
            }
            break;

            case IF_RMPSG_MGMT_PS: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint8_t ps;

                memcpy(&iftype, &req[3], req[1]);
                memcpy(&ps, &req[3] + req[1], req[2]);

                ret = BWIFI_HAL_API_CALL(ps_mode_set, iftype, ps);
                rsp_len = sizeof(int);
            }
            break;
#ifdef __AP_MODE__
            case IF_RMPSG_MGMT_AP_UP: {
                ret = BWIFI_HAL_API_CALL(softap_start);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_DISCONN_STA: {
                uint8_t *ucMac = (uint8_t *)buf;

                ret = BWIFI_HAL_API_CALL(softap_disconnect_sta, ucMac);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_DOWN: {
                ret = BWIFI_HAL_API_CALL(softap_stop);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_CFG: {
                struct bwifi_ap_info *info;

                info = (struct bwifi_ap_info *)buf;
                ret = BWIFI_HAL_API_CALL(softap_config_set, info);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_SET_STA_NUM: {
                int num;

                memcpy(&num, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(softap_peer_num_set, num);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_ADD_VENDOR_IE: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t ie[128];
                size_t ie_len;

                memcpy(ie, &req[3], req[1]);
                memcpy(&ie_len, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(softap_vendor_elements_set, ie, ie_len);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_AP_GET_STA_INFO: {
                struct bwifi_mac_addr *mac_list;
                int count;

                mac_list = (struct bwifi_mac_addr *)(response + hd_len);
                memcpy(&count, buf, sizeof(int));
                rsp_len = sizeof(struct bwifi_mac_addr) * count;
                WIFI_MGMT_ASSERT(msg, rsp_len, rsp_buf_len, count);

                ret = BWIFI_HAL_API_CALL(softap_peer_query, mac_list, count);
            }
            break;
#endif
            case IF_RMPSG_MGMT_SW_CH: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint8_t channel;
                uint8_t bandwidth;
                uint8_t csa_count;
                uint8_t is_6ghz;

                memcpy(&iftype, &req[5], req[1]);
                memcpy(&channel, &req[5] + req[1], req[2]);
                memcpy(&bandwidth, &req[5] + req[1] + req[2], req[3]);
                memcpy(&csa_count, &req[5] + req[1] + req[2] + req[3], req[4]);
                memcpy(&is_6ghz, &req[5] + req[1] + req[2] + req[3] + req[4], req[5]);
                ret = BWIFI_HAL_API_CALL(channel_switch, iftype, channel, bandwidth, csa_count, is_6ghz);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_SET_COUNTRY: {
                char *country;

                country = (char *)buf;
                ret = BWIFI_HAL_API_CALL(set_country_code, country);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_COUNTRY: {
                char *country;

                country = (char *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_country_code, country);
                rsp_len = strlen(country);
            }
            break;

            case IF_RMPSG_MGMT_WPA_LOG: {
                char *level = (char *)buf;

                ret = BWIFI_HAL_API_CALL(set_wpa_log_level, level);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_PROBE_REQ_FILTER: {
                uint8_t enable = *(uint8_t *)buf;

                ret = BWIFI_HAL_API_CALL(set_probe_req_filter, enable);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_SEND_MLME: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint8_t *data;
                size_t data_len;
                int noack;
                uint8_t chan;

                memcpy(&iftype, &req[6], req[1]);
                //memcpy(data, &req[6] + req[1], req[2]);
                data = &req[6] + req[1];
                memcpy(&data_len, &req[6] + req[1] + req[2], req[3]);
                memcpy(&noack, &req[6] + req[1] + req[2] + req[3], req[4]);
                memcpy(&chan, &req[6] + req[1] + req[2] + req[3] + req[4], req[5]);
                ret = BWIFI_HAL_API_CALL(send_mgmt_frame,
                                         iftype,
                                         data,
                                         data_len,
                                         noack,
                                         chan);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_SET_FIX_RATE: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t addr[ETH_ALEN];
                uint32_t rate_idx;

                memcpy(addr, &req[3], req[1]);
                memcpy(&rate_idx, &req[3] + req[1], req[2]);
                if (net_is_zero_mac(addr))
                    ret = BWIFI_HAL_API_CALL(data_rate_set, NULL, rate_idx);
                else
                    ret = BWIFI_HAL_API_CALL(data_rate_set, addr, rate_idx);

                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_NOA_REQUEST: {
                uint8_t *req = (uint8_t*)buf;
                uint8_t iftype;
                struct bwifi_noa_config config;

                memcpy(&iftype, &req[3], req[1]);
                memcpy(&config, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(noa_request, iftype, &config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_TWT_SETUP: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t addr[ETH_ALEN] = {0};
                uint8_t setup_type = 0;
                struct bwifi_twt_config config = {0};

                memcpy(addr, &req[4], req[1]);
                memcpy(&setup_type, &req[4] + req[1], req[2]);
                memcpy(&config, &req[4] + req[1] + req[2], req[3]);
                ret = BWIFI_HAL_API_CALL(twt_setup,
                                         addr,
                                         setup_type,
                                         &config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_TWT_TEARDOWN: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t addr[ETH_ALEN] = {0};
                uint8_t flow_id = 0;

                memcpy(addr, &req[3], req[1]);
                memcpy(&flow_id, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(twt_teardown,
                                         addr,
                                         flow_id);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_COEX_CMD: {
                uint8_t *req = (uint8_t *)buf;
                struct coex_cmd_param param = {0};

                memcpy(&param.id, &req[3], req[1]);
                param.value = malloc(req[2]);
                if (param.value == NULL) {
                    RPMSG_DEVICE_TRACE(0, "IF_RMPSG_MGMT_COEX_CMD malloc param buf failed\n");
                    ret = -1;
                    rsp_len = sizeof(int);
                    break;
                }
                memcpy(param.value, &req[3] + req[1], req[2]);
                param.len = req[2] / sizeof(uint32_t);

                ret = BWIFI_HAL_API_CALL(coex_cmd, param);
                rsp_len = sizeof(int);

                if (param.value)
                    free(param.value);
            }
            break;

            case IF_RMPSG_MGMT_WIFI_RESET: {
                /* Clear netif */
                for (int i = 0; i < WIFI_IF_MAX; i++) {
                    rpmsg_netif[i] = NULL;
                }
                #if defined(WIFI_BT_COEX_SERVICE)
                coex_service_deinit(COEX_SRV_USER_WIFI);
                #endif
                ret = BWIFI_HAL_API_CALL(reset);
                rsp_len = sizeof(int);

                /* Get netif */
                for (int i = 0; i < WIFI_IF_MAX; i++) {
                    rpmsg_netif[i] = rpmsg_wifi_get_netif(i);
                }
                #if defined(WIFI_BT_COEX_SERVICE)
                coex_service_init(COEX_SRV_USER_WIFI);
                #endif
            }
            break;

            case IF_RMPSG_MGMT_STR_CMD: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t type;
                char cmd_buf[128];
                char *rsp_buf;
                size_t rsp_size;

                memset(cmd_buf, 0, sizeof(cmd_buf));
                memcpy(&type, &req[4], req[1]);
                memcpy(cmd_buf, &req[4] + req[1], req[2]);
                memcpy(&rsp_size, &req[4] + req[1] + req[2], req[3]);
                rsp_buf = (char *)(response + hd_len);
                WIFI_MGMT_ASSERT(msg, rsp_size, rsp_buf_len, 0);

                if (strstr((char *)cmd_buf, "start")) {
                    need_reboot = 1;
                    ret = 0;
                    rsp_len = sizeof(int);
                } else {
                    ret = BWIFI_HAL_API_CALL(str_cmd, type, cmd_buf, rsp_buf, rsp_size);
                    rsp_len = strlen((const char *)rsp_buf);
                }
            }
            break;

            case IF_RMPSG_MGMT_DAT_CMD: {
                static int total_len = 0, recv_len = 0;
                static uint8_t *recv_buf = NULL;
                static uint8_t type = 0;

                ret = 0;
                rsp_len = sizeof(int);
                if (total_len) {
                    if (type == DATA_CMD_RF_POWER_CFG_GET_TABLE) {
                        rsp_buf_len = recv_len;
                        response = recv_buf + RPMSG_TOTAL_HDR_LEN;
                        ret = BWIFI_HAL_API_CALL(dat_cmd, type, response + hd_len, total_len);
                        rsp_len = total_len;
                        total_len = 0;
                        recv_len = 0;
                    } else {
                        ASSERT((recv_len + len) <= total_len, "DATA_CMD_RF_POWER_CFG_SET_TABLE recv_len too large!");
                        memcpy(recv_buf + recv_len, buf, len);
                        recv_len += len;
                        if (recv_len >= total_len) {
                            ret = BWIFI_HAL_API_CALL(dat_cmd, type, recv_buf, total_len);
                            total_len = 0;
                            recv_len = 0;
                            free(recv_buf);
                            recv_buf = NULL;
                        }
                    }
                } else {
                    type = buf[0];
                    memcpy(&total_len, &buf[1], sizeof(size_t));
                    if (type == DATA_CMD_RF_POWER_CFG_GET_TABLE) {
                        recv_len = total_len + RESPONSE_HEAD_LEN;
                        recv_buf = net_malloc(recv_len);
                        if (recv_buf == NULL) {
                            RPMSG_DEVICE_TRACE(0, "DATA_CMD_RF_POWER_CFG_GET_TABLE malloc recv_buf(len=%d) failed\n", recv_len);
                            ret = -1;
                            rsp_len = sizeof(int);
                            total_len = 0;
                            recv_len = 0;
                        }
                    } else {
                        recv_buf = malloc(total_len);
                        if (recv_buf == NULL) {
                            RPMSG_DEVICE_TRACE(0, "DATA_CMD_RF_POWER_CFG_SET_TABLE malloc recv_buf(len=%d) failed\n", total_len);
                            ret = -1;
                            rsp_len = sizeof(int);
                            total_len = 0;
                            recv_len = 0;
                        }
                        break;
                    }
                }
            }
            break;

#ifdef __P2P_MODE_SUPPORT__
            case IF_RMPSG_P2P_CMD: {
                int init = 0, deinit = 0;
                uint8_t *req = (uint8_t *)buf;
                uint8_t cmd_buf[128];
                uint8_t *rsp_buf;
                size_t rsp_size;

                memset(cmd_buf, 0, sizeof(cmd_buf));
                memcpy(cmd_buf, &req[3], req[1]);
                memcpy(&rsp_size, &req[3] + req[1], req[2]);

                rsp_buf = response + hd_len;
                WIFI_MGMT_ASSERT(msg, rsp_size, rsp_buf_len, 0);

                if (strcmp((char *)cmd_buf, BWIFI_P2P_INIT) == 0) {
                    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);
                    RPMSG_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
                    init = 1;
                } else if (strcmp((char *)cmd_buf, BWIFI_P2P_DEINIT) == 0) {
                    deinit = 1;
                }

                ret = BWIFI_HAL_API_CALL(p2p_cmd, cmd_buf, strlen((char *)cmd_buf),
                                         (char *)rsp_buf, (int *)&rsp_size);

                if ((ret != 0 && init == 1) || (ret == 0 && deinit == 1)) {
                    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
                    RPMSG_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
                }

                rsp_len = strlen((char *)rsp_buf);
            }
            break;

            case IF_RMPSG_P2P_PERSISTENT_CONNECT: {
                struct bwifi_p2p_connect_config p_config = {0};
                memcpy(&p_config, (struct bwifi_p2p_connect_config *)buf,
                       sizeof(struct bwifi_p2p_connect_config));

                ret = BWIFI_HAL_API_CALL(p2p_persistent_connect, &p_config);

                rsp_len = sizeof(int);
            }
            break;
#endif

            case IF_RMPSG_MGMT_EXT_VENDOR_CMD: {
                struct ext_vendor_cmd_info_hdr *cmd = (struct ext_vendor_cmd_info_hdr *)buf;
                if (cmd->cmd_id & VENDOR_CMD_GET_INFO) {
                    ret = BWIFI_HAL_API_CALL(ext_vendor_cmd, cmd);
                    if (!ret) {
                        if (cmd->cmd_len <= rsp_buf_len - RESPONSE_HEAD_LEN) {
                            memcpy(response + hd_len, cmd + 1, cmd->cmd_len);
                            rsp_len = cmd->cmd_len;
                        } else {
                            TRACE(0, "Response buffer size (%d) is not large enough (need %d)\n",
                                  rsp_buf_len, cmd->cmd_len + RESPONSE_HEAD_LEN);
                            ret = -1;
                            rsp_len = sizeof(int);
                            break;
                        }
                    } else {
                        rsp_len = sizeof(int);
                        break;
                    }
                } else {
                    ret = BWIFI_HAL_API_CALL(ext_vendor_cmd, cmd);
                    rsp_len = sizeof(int);
                }
            }
            break;
#ifdef __RXF_HELPER__
            case IF_RMPSG_MGMT_RXF_ENABLE: {
                uint8_t enable = *((uint8_t *)buf);

                ret = BWIFI_HAL_API_CALL(rxf_enable, enable);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_RXF_UPDATE: {
                if (len == PADDING_LEN &&
                    strncmp((char *)buf, PADDING_NULL, len) == 0) {
                    ret = BWIFI_HAL_API_CALL(rxf_update, NULL, 0);
                } else {
                    ret = BWIFI_HAL_API_CALL(rxf_update, buf, len);
                }
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_MULTICAST_FILTER__
            case IF_RMPSG_MGMT_MULTICAST_FILTER: {
                struct multicast_filter_param *param = (struct multicast_filter_param *)buf;

                ret = BWIFI_HAL_API_CALL(set_multicast_filter, param);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_BROADCAST_FILTER__
            case IF_RMPSG_MGMT_BROADCAST_FILTER: {
            uint8_t enable = *((uint8_t *)buf);

            ret = BWIFI_HAL_API_CALL(set_broadcast_filter, enable);
            rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_ARP_OFFLOAD__
            case IF_RMPSG_MGMT_ARP_OFFLOAD: {
                uint32_t addr = *((uint32_t *)buf);

                ret = BWIFI_HAL_API_CALL(set_arp_offload, addr);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
            case IF_RMPSG_MGMT_ARP_KEEPALIVE: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint8_t enable;

                memcpy(&iftype, &req[3], req[1]);
                memcpy(&enable, &req[3] + req[1], req[2]);

                ret = BWIFI_HAL_API_CALL(set_arp_keepalive, iftype, enable);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_BEACON_FILTER__
            case IF_RMPSG_MGMT_BEACON_FILTER: {
                uint8_t enable = *((uint8_t *)buf);

                ret = BWIFI_HAL_API_CALL(set_beacon_filter, enable);
                rsp_len = sizeof(int);
            }
            break;
#endif

            case IF_RMPSG_MGMT_RATE_STATS_EN: {
                bool enable = *(bool *)buf;
                ret = BWIFI_HAL_API_CALL(rate_stats_en, enable);
                rsp_len = sizeof(int);
            }
            break;

            case IF_RMPSG_MGMT_GET_TP_DGB_STATS: {
                struct bwifi_tp_dbg_stats *stats;
                stats = (struct bwifi_tp_dbg_stats *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_tp_dbg_stats, stats);
                rsp_len = sizeof(struct bwifi_tp_dbg_stats);
            }
            break;

            case IF_RMPSG_MGMT_GET_LP_DBG_INFO: {
                struct bwifi_lp_dbg_info *lp_info;
                lp_info = (struct bwifi_lp_dbg_info *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_lp_dbg_info, lp_info);
                rsp_len = sizeof(struct bwifi_lp_dbg_info);
            }
            break;

            default:
            break;
        }

        /* fill wifi mgmt response header */
        memcpy(response, &rsp_len, RPMSG_LOCAL_RESP_LEN);
        memcpy(response + RPMSG_LOCAL_RESP_LEN, &ret, RPMSG_LOCAL_RETU_LEN);

        response = response - RPMSG_TOTAL_HDR_LEN;
        tx_len = hd_len + rsp_len;
        ctrl_hdr = (struct rpmsg_ctrl_header *)response;
        data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
        rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
        rpmsg_data_header_fill(msg, tx_len, data_hdr, response);

        /* Acknowledge the mgmt message to rpmsg host; */
        ret = rpmsg_device_send_mgmt_to_peer(ctrl_hdr, true);

        if (response && response != response_buf) {
            /* release response buffer from net_malloc() */
            net_free(response);
        }

        if (need_reboot) {
            extern int wifi_rf_enter_test_mode();
            uint8_t replay[RPMSG_TOTAL_HDR_LEN] = {0};

            ctrl_hdr = (struct rpmsg_ctrl_header *)replay;
            data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
            rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
            rpmsg_data_header_fill(IF_RMPSG_MGMT_DEV_REBOOT, 0, data_hdr, replay);

            rpmsg_device_send_mgmt_to_peer(ctrl_hdr, false);

            wifi_rf_enter_test_mode();
        }
    } else {
        RPMSG_DEVICE_TRACE(0, "wrong msg(%d) from host!!!", msg);
    }
}
