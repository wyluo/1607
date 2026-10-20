/***************************************************************************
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

#include "cmsis_os.h"
#include "net_list.h"
#include "rtos_rpmsg_msg.h"
#include "rpmsg_host_adapter.h"
#include "wifi_host_rpmsg.h"
#include "bwifi_interface.h"
#if defined(USE_BES_RPCHAN)
#include "rpchan/bes_rpchan.h"
#endif
#if defined(OPENAMP_RPTUN)
#include "open-amp/rptun.h"
#endif

/* Thread signals for rpmsg_host_daemon thread */
#define SIGNAL_RPMSG_HOST_DAEMON_WIFI_INIT          (1 << 0)
#define SIGNAL_RPMSG_HOST_DAEMON_WIFI_DEINIT        (1 << 1)
#define SIGNAL_RPMSG_HOST_DAEMON_DEV_DEINIT         (1 << 6)

/* Thread signals for host_bus_main thread
 * *_NOTIFY: host to slave
 * *_IND: slave to host
 * No mark: Internal notifications of the host
 */
#define SIGNAL_RPMSG_HOST_BUS_RX_IND                (1 << 0)
#define SIGNAL_RPMSG_HOST_BUS_STATE_CHANED          (1 << 1)
#define SIGNAL_RPMSG_HOST_BUS_TX_NOTIFY             (1 << 2)
#define SIGNAL_RPMSG_HOST_BUS_RX_DONE_NOTIFY        (1 << 3)

/* The maximum counts of the free rx for a single rpmsg send */
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
#define RPMSG_HOST_FREE_RX_CNT_MAX                  (8)
#endif

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
SRAM_BSS_LOC static struct rpmsg_host_tx_header rpmsg_host_tx_hdr;
static struct list_head rpmsg_host_tx_list, rpmsg_host_free_rx_list;
static uint32_t rpmsg_host_free_rx_cnt = 0;
osMutexId_t rpmsg_host_tx_mutex;
const osMutexAttr_t rpmsg_host_tx_mutex_attr = {
    "rpmsg_host_tx_mutex",
    osMutexPrioInherit,
    NULL,
    0
};
#endif

static enum RPMSG_HOST_BUS_SM host_bus_state = HOST_BUS_IDLE;

osMutexId_t     txrx_mutex;
const osMutexAttr_t    txrx_mutex_attr = {
    "txrx_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static osMutexId_t     rpmsg_init_mutex;
const osMutexAttr_t    rpmsg_init_mutex_attr = {
    "rpmsg_init_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static bool wifi_reinit = false;
static bool host_adapter_inited = false;
static bool device_is_ready = false;

static osThreadId_t rpmsg_host_bus_tid = NULL;
static osThreadId_t rpmsg_host_daemon_tid = NULL;

static RPMSG_RECV_DATA_HANDLER wifi_recv_handler_cb = NULL;
struct rpmsg_if_buf *wifi_dev_buf;

static int host_recv_handler(struct rpmsg_data_header *hdr);

static int rpmsg_host_adapter_init(void)
{
    /* Check if this is the first time this function be called. */
    if (host_adapter_inited) {
        RPMSG_HOST_TRACE(0, "rpmsg host adapter has inited");
        return 0;
    }

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    rpmsg_host_tx_mutex = osMutexNew(&rpmsg_host_tx_mutex_attr);
    if (!rpmsg_host_tx_mutex) {
        RPMSG_HOST_TRACE(0, "create tx mutex failed!");
        return -12;
    }

    INIT_LIST_HEAD(&rpmsg_host_tx_list);
    INIT_LIST_HEAD(&rpmsg_host_free_rx_list);
#endif

    txrx_mutex = osMutexNew(&txrx_mutex_attr);
    if (!txrx_mutex) {
        RPMSG_HOST_TRACE(0, "create txrx mutex failed!");
        return -12;
    }

    host_adapter_inited = true;
    return 0;
}

static int rpmsg_host_adapter_deinit(void)
{
    if (!host_adapter_inited) {
        RPMSG_HOST_TRACE(0, "rpmsg host adapter has deinited");
        return 0;
    }

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    if (rpmsg_host_tx_mutex) {
        osMutexDelete(rpmsg_host_tx_mutex);
        rpmsg_host_tx_mutex = NULL;
    }
#endif

    if (txrx_mutex) {
        osMutexDelete(txrx_mutex);
        txrx_mutex = NULL;
    }

    host_adapter_inited = false;
    return 0;
}

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
static bool rpmsg_host_get_tx_list(struct list_head *tx_list)
{
    irqstate_t flags;

    /* Merge the tx-list and free-rx-list */
    flags = enter_critical_section();
    rpmsg_host_free_rx_cnt = 0;
    list_splice_tail_init(&rpmsg_host_free_rx_list, tx_list);
    list_splice_tail_init(&rpmsg_host_tx_list, tx_list);
    leave_critical_section(flags);

    return !list_empty(tx_list);
}

static int rpmsg_host_aggr_tx(struct list_head *tx_list)
{
    int ret = 0;
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)&rpmsg_host_tx_hdr.ctrl_hdr;
    struct rpmsg_data_header *hdr = NULL;
    struct rpmsg_buf_desc *desc = NULL;
    uint16_t hdr_len = 0;
    struct list_head list_sent;

    /* Construct the rpmsg header */
    list_for_each_entry(desc, tx_list, head) {
        hdr = (struct rpmsg_data_header *)desc->buf;
        memcpy(rpmsg_host_tx_hdr.data_hdr + hdr_len, hdr, RPMSG_DATA_HEADER_LEN);
        hdr_len += RPMSG_DATA_HEADER_LEN;
        if (hdr_len >= RPMSG_IF_HOST_AGGR_TX_CNT_MAX * RPMSG_DATA_HEADER_LEN) {
            break;
        }
    }

    if (hdr_len > 0) {
        /* Delete the processed nodes from the tx list */
        if (tx_list == &desc->head) {
            INIT_LIST_HEAD(tx_list);
        } else {
            INIT_LIST_HEAD(&list_sent);
            list_cut_position(&list_sent, tx_list, &desc->head);
        }

        /* Fill in the rpmsg control header and send it */
        rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, hdr_len);
        ret = bwifi_send_data_buf(0, (uint8_t **)&rpmsg_host_tx_hdr, RPMSG_CTRL_HDR_LEN + hdr_len);
        if (ret) {
            TRACE(0, "%s,Error! Send rpmsg data failed.ret:%d", __func__, ret);
        }
    }

    return ret;
}

static int rpmsg_host_tx_process(void)
{
    int ret = 0;
    struct list_head tx_list;

    /* Hold the mutex lock */
    osMutexAcquire(rpmsg_host_tx_mutex, osWaitForever);

    /* Init the local tx list */
    INIT_LIST_HEAD(&tx_list);

    /* Aggregate sending data */
    while (rpmsg_host_get_tx_list(&tx_list)) {
        ret = rpmsg_host_aggr_tx(&tx_list);
        if (ret) {
            break;
        }
    }

    /* Release the mutex lock */
    osMutexRelease(rpmsg_host_tx_mutex);

    return ret;
}

int rpmsg_host_wifi_notify_tx(uint8_t *buf)
{
    struct rpmsg_buf_desc *desc = (struct rpmsg_buf_desc *)buf;
    irqstate_t flags;

    flags = enter_critical_section();
    list_add_tail(&desc->head, &rpmsg_host_tx_list);
    leave_critical_section(flags);

    osSignalSet(rpmsg_host_bus_tid, SIGNAL_RPMSG_HOST_BUS_TX_NOTIFY);

    return 0;
}

int rpmsg_host_wifi_notify_rx_done(uint8_t *buf)
{
    int ret = 0;
    struct rpmsg_buf_desc *desc = (struct rpmsg_buf_desc *)buf;
    irqstate_t flags;
    bool tx_direct = false;

    flags = enter_critical_section();
    list_add_tail(&desc->head, &rpmsg_host_free_rx_list);
    rpmsg_host_free_rx_cnt++;
    tx_direct = rpmsg_host_free_rx_cnt >= RPMSG_HOST_FREE_RX_CNT_MAX;
    leave_critical_section(flags);

    if (tx_direct) { // When the rx free count reaches the threshold, send immediately
        ret = rpmsg_host_tx_process();
        if (ret) {
            TRACE(0, "%s host rpmsg tx failed!! ret:%d", __func__, ret);
        }
    } else {
        osSignalSet(rpmsg_host_bus_tid, SIGNAL_RPMSG_HOST_BUS_RX_DONE_NOTIFY);
    }

    return ret;
}
#endif

static int rpmsg_host_recv_from_peer(void)
{
    int ret = 0;
    struct rpmsg_data_header rpmsg_hdr = {0};

    /* Rpmsg host received some data. */
    if (host_bus_state == HOST_BUS_RUNNING) {
        while (RPMSG_HOST_DRV_API_CALL(read,
                                       (uint8_t *)&rpmsg_hdr,
                                       RPMSG_DATA_HEADER_LEN) == RPMSG_DATA_HEADER_LEN) {
            /* The received data is in buf, handle it here;
            * Sending data to device is not allow here as it can cause a dead lock issue.
            */
            host_recv_handler(&rpmsg_hdr);
        }
    }

    return ret;
}

static void rpmsg_host_bus_txrx_proc(void)
{
    osEvent evt;

    for(;;) {
        evt = osSignalWait(0, osWaitForever);
        if (evt.status == osEventSignal) {
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
            if (evt.value.signals & SIGNAL_RPMSG_HOST_BUS_TX_NOTIFY ||
                evt.value.signals & SIGNAL_RPMSG_HOST_BUS_RX_DONE_NOTIFY) {
                int ret = rpmsg_host_tx_process();
                if (ret) {
                    TRACE(0, "%s host rpmsg tx failed!! ret:%d", __func__, ret);
                }
            }
#endif

            if (evt.value.signals & SIGNAL_RPMSG_HOST_BUS_RX_IND) {
                rpmsg_host_recv_from_peer();
            }

            if (evt.value.signals & SIGNAL_RPMSG_HOST_BUS_STATE_CHANED) {
                break;
            }
        }
    }
}

/* Sdio host  send data to rpmsg device;
 * msg: message type;
 * len: length to be transmitted in bytes;
 * tmo: max time(ms) to wait the completion of the transmit;
 * Return 0 if succeed, -2 if timeout, others if unknown error;
 */
static int host_send_to_peer(enum IF_RMPSG_MSG_TYPE msg,
                             void *buf,
                             uint32_t len,
                             uint32_t tmo)
{
    int ret;
    uint32_t reg_addr = 0;

    if (msg >= IF_RMPSG_MSG_LAST || !buf || len >= (RPMSG_DATA_MAX_LEN)
        || !host_adapter_inited || !device_is_ready) {
        return -22; //EINVAL
    }

    /* Take a mutex */
    osMutexAcquire(txrx_mutex, osWaitForever);

    ret = RPMSG_HOST_DRV_API_CALL(write, reg_addr, (uint8_t *)buf, len);
    /* Send app data to peer device; */
    if (ret) {
        RPMSG_HOST_TRACE(0, "ERROR! %s ret:%d", __func__, ret);
    }

    osMutexRelease(txrx_mutex);

    return ret;
}

void rpmsg_host_notify_data_done(void)
{
    struct rpmsg_ctrl_header ctrl_hdr;

    rpmsg_ctrl_header_fill(&ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_DONE, 0);
    rpmsg_host_send_wifi_mgmt(IF_RMPSG_MGMT_HANDLE_DAT_DONE, &ctrl_hdr, RPMSG_CTRL_HDR_LEN);
}

static void rpmsg_host_notify_evt_done(void)
{
    struct rpmsg_ctrl_header ctrl_hdr;

    rpmsg_ctrl_header_fill(&ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_EVT_DONE, 0);
    rpmsg_host_send_wifi_mgmt(IF_RMPSG_MGMT_HANDLE_EVT_DONE, &ctrl_hdr, RPMSG_CTRL_HDR_LEN);
}

static int host_recv_handler(struct rpmsg_data_header *hdr)
{
    enum IF_RMPSG_MSG_TYPE msg;

    //RPMSG_HOST_TRACE(0, "%s msg:%d, len:%u, payload_addr:0x%x", __func__, hdr->msg_type, hdr->msg_len, hdr->payload_addr);
    msg = hdr->msg_type;

    if (msg < IF_RMPSG_MGMT_FIRST) {
        /* Data type process */
        if (wifi_recv_handler_cb != NULL) {
            wifi_recv_handler_cb(msg, (uint8_t *)hdr->payload_addr, hdr->msg_len);
        }

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
        rpmsg_host_notify_data_done();
#endif
    } else if (msg >= IF_RMPSG_MGMT_DEVICE_READY && msg <= IF_RMPSG_MGMT_HEARTBEAT) {
        /* sys mgmt */
        if (msg == IF_RMPSG_MGMT_DEVICE_READY) {
            device_is_ready = true;
            wifi_dev_buf = (struct rpmsg_if_buf *)hdr->payload_addr;
            if (wifi_reinit) {
                osThreadFlagsSet(rpmsg_host_daemon_tid, SIGNAL_RPMSG_HOST_DAEMON_WIFI_INIT);
                wifi_reinit = false;
            }
        } else if (msg == IF_RMPSG_MGMT_DEV_REBOOT) {
            osThreadFlagsSet(rpmsg_host_daemon_tid, SIGNAL_RPMSG_HOST_DAEMON_WIFI_DEINIT);
            wifi_reinit = true;
            device_is_ready = false;
            wifi_dev_buf = NULL;
            host_bus_state = HOST_BUS_TESTMODE;
            osSignalSet(rpmsg_host_bus_tid, SIGNAL_RPMSG_HOST_BUS_STATE_CHANED);
            RPMSG_HOST_TRACE(0, "OK_BES_RF: enter wifi rf test mode");
        } else if (msg == IF_RMPSG_MGMT_DEV_DEINIT) {
            RPMSG_HOST_TRACE(0, "rpmsg device deinited");
            host_bus_state = HOST_BUS_DEINIT;
            osSignalSet(rpmsg_host_bus_tid, SIGNAL_RPMSG_HOST_BUS_STATE_CHANED);
        }
    } else if (msg > IF_RMPSG_WIFI_MGMT_FIRST && msg < IF_RMPSG_WIFI_MGMT_LAST) {
        /* wifi mgmt */
        if (wifi_recv_handler_cb != NULL) {
            wifi_recv_handler_cb(msg, (uint8_t *)hdr->payload_addr, hdr->msg_len);
        }

        rpmsg_host_notify_evt_done();
    } else if (msg >= IF_RMPSG_MGMT_LAST) {
        RPMSG_HOST_TRACE(0, "Invalid msg(%d) from device!!!", msg);
    }

    return 0;
}

static void rpmsg_host_irq_handler(enum RPMSG_DRV_IRQ_T irq_type)
{
    if (irq_type == RPMSG_DRV_IRQ_RXDONE) {
        osSignalSet(rpmsg_host_bus_tid, SIGNAL_RPMSG_HOST_BUS_RX_IND);
    }
}

static const osThreadAttr_t host_bus_main_attr = {
    .stack_size = 2048,
    .priority = osPriorityHigh,
    .name = "host_bus_main",
};

static void host_bus_main(void *argument)
{
    int ret = 0;
    enum RPMSG_HOST_BUS_SM *sm = (enum RPMSG_HOST_BUS_SM *)argument;

    for(;;) {
        /* state machine turnning */
        switch (*sm) {
            case HOST_BUS_IDLE: {

                ret = RPMSG_HOST_DRV_API_CALL(open, rpmsg_host_irq_handler);
                /* ret may equal to HAL_RPMSG_HOST_RESPONSE_TIMEOUT_BAR when device is 2005 now. */
                if (ret == 0) {
                    rpmsg_host_adapter_init();
                    *sm = HOST_BUS_INIT;
                } else {
                    RPMSG_HOST_TRACE(0, "rpmsg host open err:%d", ret);
                    osDelay(1000);
                }
            }
            break;

            case HOST_BUS_INIT: {
                *sm = HOST_BUS_RUNNING;
            }
            break;

            case HOST_BUS_RUNNING: {
                rpmsg_host_bus_txrx_proc();
            }
            break;

            case HOST_BUS_TESTMODE: {
                RPMSG_HOST_TRACE(0, "device enter test mode");
                RPMSG_HOST_DRV_API_CALL(close);
                osDelay(500);
                *sm = HOST_BUS_IDLE;
            }
            break;

            case HOST_BUS_ERROR: {
                RPMSG_HOST_TRACE(0, "rpmsg error detected, will reset rpmsg slave device!");
                device_is_ready = false;
                wifi_dev_buf = NULL;
                RPMSG_HOST_DRV_API_CALL(close);
                osDelay(500);
                rpmsg_host_adapter_deinit();
                *sm = HOST_BUS_IDLE;
                /* TODO: reset rpmsg device */
                RPMSG_HOST_TRACE(0, "Trying to re-sync with rpmsg slave device.");
                bwifi_deinit(0);
            }
            break;

            case HOST_BUS_DEINIT: {
                osMutexAcquire(rpmsg_init_mutex, osWaitForever);
                RPMSG_HOST_TRACE(0, "rpmsg device deinit, will close rpmsg!");
                device_is_ready = false;
                RPMSG_HOST_DRV_API_CALL(close);
                osDelay(500);
                rpmsg_host_adapter_deinit();
                *sm = HOST_BUS_IDLE;
                RPMSG_HOST_TRACE(0, "exit thread: host_bus_main");
                rpmsg_host_bus_tid = NULL;
                host_bus_state = HOST_BUS_IDLE;
                osMutexRelease(rpmsg_init_mutex);
                osThreadExit();
            }
            break;

            default:
            break;
        }
    }
}

static const osThreadAttr_t rpmsg_host_daemon_attr = {
    .stack_size = 2048,
    .priority = osPriorityNormal,
    .name = "rpmsg_host_daemon",
};

static void rpmsg_host_daemon(void *argument)
{
    for(;;) {
        uint32_t flags = osThreadFlagsWait(CMSIS_V1_SIGNAL_ANY, osFlagsWaitAny, osWaitForever);
        if((flags > 0U) && (flags < 0x80000000U)) {
            if (flags & SIGNAL_RPMSG_HOST_DAEMON_WIFI_INIT) {
                RPMSG_HOST_TRACE(1, "rpmsg host wifi init.");
                bwifi_init();
#if defined(__A7_DSP_ENABLE__) && defined(CP_AS_SUBSYS)
                bes_rpchan_start(RPCHAN_CORE_A7C0);//2003 start A7 after wifi cail
#endif
            }

            if (flags & SIGNAL_RPMSG_HOST_DAEMON_WIFI_DEINIT) {
                RPMSG_HOST_TRACE(1, "rpmsg host wifi deinit.");
                bwifi_deinit(0);
            }

            if (flags & SIGNAL_RPMSG_HOST_DAEMON_DEV_DEINIT) {
                RPMSG_HOST_TRACE(1, "rpmsg host dev deinit.");
                RPMSG_HOST_TRACE(0, "exit thread: rpmsg_host_daemon");
                rpmsg_host_daemon_tid = NULL;
                osThreadExit();
            }
            /* TODO: rpmsg host recovery when device exception occurred */
        }
    }
}

int rpmsg_host_wifi_init(void)
{
    wifi_host_rpmsg_init();

    if (rpmsg_init_mutex == NULL) {
        rpmsg_init_mutex = osMutexNew(&rpmsg_init_mutex_attr);
    }
    RPMSG_HOST_ASSERT(rpmsg_init_mutex, "create rpmsg_init_mutex failed!");

    osMutexAcquire(rpmsg_init_mutex, osWaitForever);

    if (device_is_ready == 0) {
        if (rpmsg_host_bus_tid == NULL) {
            rpmsg_host_bus_tid = osThreadNew(host_bus_main, &host_bus_state, &host_bus_main_attr);
        }
        RPMSG_HOST_ASSERT(rpmsg_host_bus_tid, "create host_bus_main thread failed!");

        if (rpmsg_host_daemon_tid == NULL) {
            rpmsg_host_daemon_tid = osThreadNew(rpmsg_host_daemon, NULL, &rpmsg_host_daemon_attr);
        }
        RPMSG_HOST_ASSERT(rpmsg_host_daemon_tid, "create rpmsg_host_daemon thread failed!");

        while (!device_is_ready) {
            osDelay(5);
        }
    }

    osThreadFlagsSet(rpmsg_host_daemon_tid, SIGNAL_RPMSG_HOST_DAEMON_WIFI_INIT);

    osMutexRelease(rpmsg_init_mutex);
    return 0;
}

int rpmsg_host_wifi_deinit(void)
{
    osMutexAcquire(rpmsg_init_mutex, osWaitForever);
    osThreadFlagsSet(rpmsg_host_daemon_tid, SIGNAL_RPMSG_HOST_DAEMON_WIFI_DEINIT);
    osThreadFlagsSet(rpmsg_host_daemon_tid, SIGNAL_RPMSG_HOST_DAEMON_DEV_DEINIT);
    osMutexRelease(rpmsg_init_mutex);
    return 0;
}

int rpmsg_host_send_data_pre(void)
{
    /* TODO: flow control maybe. */
    return 0;
}

/*
 * Send a DATA message (wifi data frame) to rpmsg device to send some application data out;
 * devnum: device number, 0 for sta and 1 for softap;
 * buf:    data to be sent.
 * len:    length of data to be sent;
 */
int rpmsg_host_send_wifi_data(uint8_t devnum, uint8_t *buf, uint32_t len)
{
    int ret = -1;

    if (!device_is_ready || !host_adapter_inited) {
        RPMSG_HOST_TRACE(1, "%s rpmsg not ready!", __func__);
        return ret;
    }

    ret = rpmsg_host_send_data_pre();

    if (ret == 0) {
        ret = host_send_to_peer(devnum, buf, len, IF_SEND_TMO);
        if (ret != 0) {
            RPMSG_HOST_TRACE(0, "%s send err:%d", __func__, ret);
        }
    }

    return ret;
}

/*
 * Send WIFI MGMT to rpmsg device with unblock;
 * msg     :wifi message to send
 * req     :application data to be sent;
 * (Note: The first 4 bytes of req should be reserved for the adapter layer to automatically fill the header,
 *        and application data should be filled into the req[4]-req[req_len].
 * req_len :total length of data and header to be sent;
 */
int rpmsg_host_send_wifi_mgmt(uint8_t msg, void *req, int req_len)
{
    int ret = -1;

    if (!device_is_ready || !host_adapter_inited) {
        RPMSG_HOST_TRACE(1, "%s rpmsg not ready.", __func__);
        return ret;
    }

    if (req == NULL || req_len > RPMSG_TOTAL_HDR_LEN) {
        RPMSG_HOST_TRACE(1, "%s msg:%d with invalid param.", __func__, msg);
        return ret;
    }

    return host_send_to_peer(msg, req, req_len, IF_SEND_TMO);
}

int rpmsg_host_wifi_handle_reg(RPMSG_RECV_DATA_HANDLER cb)
{
    wifi_recv_handler_cb = cb;
    return 0;
}

int rpmsg_host_wifi_wakeup_tx(bool wakeup)
{

    struct rpmsg_ctrl_header ctrl_hdr;
    uint8_t type = wakeup ? IF_RPMSG_CTRL_HDR_TYPE_WAKEUP_TX : IF_RPMSG_CTRL_HDR_TYPE_SLEEP_TX;

    rpmsg_ctrl_header_fill(&ctrl_hdr, type, 0);

    return rpmsg_host_send_wifi_mgmt(IF_RMPSG_MGMT_WAKEUP_TX, &ctrl_hdr, RPMSG_CTRL_HDR_LEN);
}

