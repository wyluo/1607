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
#ifdef OPENAMP_ENABLE
#include "open-amp/rptun.h"
#ifdef USE_BES_RPCHAN
#include "rpchan/bes_rpchan.h"
#endif
#endif
#include "hal_sysfreq.h"
#include "hal_rmt_ipc.h"
#include "net_system.h"
#if (WIFI_STACK_VER == 2)
#include "net_def.h"
#endif
#include "rpmsg_device_adapter.h"
#include "hexdump.h"
#include "multi_heap.h"
#include "cmsis_os.h"
#include "atomic.h"

#if (WIFI_HAL_RPMSG_RAM_BASE == 0)
static SYNC_FLAGS_LOC uint8_t wifi_ram[WIFI_HAL_RPMSG_RAM_SIZE];
#undef WIFI_HAL_RPMSG_RAM_BASE
#define WIFI_HAL_RPMSG_RAM_BASE &wifi_ram[0]
#endif

#ifndef RPMSG_WIFI_SERVER_NAME
#define RPMSG_WIFI_SERVER_NAME     m55c0
#endif

#ifndef RPMSG_WIFI_ENDPNT_NAME
#define RPMSG_WIFI_ENDPNT_NAME     "rpmsg-wifi-ept"
#endif

struct wifi_dev_rpmsg_t {
    struct rpmsg_endpoint   ept;
};

static struct wifi_dev_rpmsg_t wifi_dev_priv;

static multi_heap_handle_t wifi_rpmsg_mem;

/* 6 bits for len, 1~8: multiplier is 64; 9~63: multiplier is 512 */
#define RPMSG_DATA_MAX_LEN                          ((63 - 8) * 512)
#define IF_SEND_TMO                                 (5*1000)

/* Thread signals for device_msg_proc thread */
#define SIGNAL_RPMSG_DEVICE_MSG_PROC_RECV_DATA      (1 << 0)

/* Thread signals for device_wifi_rx thread */
#define SIGNAL_RPMSG_DEVICE_WIFI_RX_RECV_WIFI_MGMT  (1 << 0)
#define SIGNAL_RPMSG_DEVICE_WIFI_RPMSG_EPT_READY    (1 << 1)

void wifi_device_rpmsg_recv_handler(uint8_t msg, void *buf_src, int len);
void wifi_device_rpmsg_mod_init(void);
static int rpmsg_device_recv_handler(struct rpmsg_buf_desc *sd_desc);

static struct list_head     g_received;

static struct rpmsg_if_buf *pdev_buf;

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
SRAM_BSS_LOC static uint8_t g_rpmsg_data_hdr_buf[RPMSG_IF_DATA_CNT][RPMSG_DATA_HEADER_LEN];
#else
static RPMSG_RECV_DATA_BUF_GET  rpmsg_device_data_buf_get = NULL;
#endif
static RPMSG_RECV_DATA_HANDLER wifi_recv_handler_cb = NULL;
struct rpmsg_buf_desc *wifi_rx_buf_desc;

static osMutexId_t  wifi_mgmt_rx_mutex;
const osMutexAttr_t wifi_mgmt_rx_mutex_attr = {
    "wifi_mgmt_rx_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static osMutexId_t  rpmsg_tx_mutex;
const osMutexAttr_t rpmsg_tx_mutex_attr = {
    "rpmsg_tx_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static osMutexId_t  rpmsg_mgmt_tx_mutex;
const osMutexAttr_t rpmsg_mgmt_tx_mutex_attr = {
    "rpmsg_mgmt_tx_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static osSemaphoreId_t rpmsg_host_dat_done_sema;
static osSemaphoreId_t rpmsg_host_evt_done_sema;

static osThreadId_t device_msg_proc_tid;
static const osThreadAttr_t rpmsg_device_msg_proc_thread_attr = {
    .name = "rpmsg_device_thread",
    .stack_size = 4096,
    .priority = osPriorityHigh,
};

static osThreadId_t device_wifi_rx_tid;
static const osThreadAttr_t rpmsg_device_wifi_rx_thread_attr = {
    .name = "device_wifi_rx_thread",
    .stack_size = 1024 * 3,
    .priority = osPriorityHigh,
};

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
int rpmsg_device_data_buf_get_reg(RPMSG_RECV_DATA_BUF_GET cb)
{
    if (cb == NULL)
        return -1;

    rpmsg_device_data_buf_get = cb;
    return 0;
}
#endif

int rpmsg_device_wifi_handle_reg(RPMSG_RECV_DATA_HANDLER cb)
{
    wifi_recv_handler_cb = cb;
    return 0;
}

static int rpmsg_mgmt_buff_init(void)
{
    static bool rpmsg_mgmt_buf_inited = false;
    int i;
    struct rpmsg_buf_desc *desc;
    uint8_t *p = NULL;

    if (rpmsg_mgmt_buf_inited) {
        RPMSG_DEVICE_TRACE(0, "rpmsg_mgmt_buff has inited");
        return 0;
    }

    for (i = 0; i < RPMSG_IF_MGMT_CNT; i++) {
        desc = (struct rpmsg_buf_desc *)&pdev_buf->rpmsg_if_mgmt_buf[i];
        desc->buf_type = BUF_TYPE_MGMT;
        p = multi_heap_malloc(wifi_rpmsg_mem, RPMSG_IF_MGMT_SIZE);
        if (p == NULL) {
            RPMSG_DEVICE_TRACE(0, "%s malloc mgmt buf failed!", __func__);
            return 0;
        }
        desc->buf_src = p;
        desc->buf = desc->buf_src;
        desc->pattern = (uint32_t)desc->buf;
        desc->buf_idx = i;
        desc->buf = ADDR_CPU_TO_DEV(desc->buf);
        desc->in_use = 0;
        //RPMSG_DEVICE_TRACE(0, "%s desc:%p buf:%p", __func__, desc, desc->buf);
    }
    rpmsg_mgmt_buf_inited = true;

    return 0;
}

int rpmsg_data_buff_init(void)
{
    static bool rpmsg_data_buf_inited = false;
    int i;
    struct rpmsg_buf_desc *desc;

    if (rpmsg_data_buf_inited) {
        RPMSG_DEVICE_TRACE(0, "rpmsg_data_buff has inited");
        return 0;
    }

    for (i = 0; i < RPMSG_IF_DATA_CNT; i++) {
        desc = (struct rpmsg_buf_desc *)&pdev_buf->rpmsg_if_data_buf[i];
        desc->buf_type = BUF_TYPE_DATA;
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
        desc->buf_src = &g_rpmsg_data_hdr_buf[i][0];
        desc->buf = desc->buf_src;
#else
        rpmsg_device_data_buf_get(&desc->buf_src, &desc->buf, RPMSG_IF_DATA_SIZE);
#endif
        ASSERT(desc->buf, "%s get data buf failed!", __func__);
        desc->pattern = (uint32_t)desc->buf;
        desc->buf_idx = i;
#if !defined(NUTTX_BUILD) && (WIFI_STACK_VER == 2)
        desc->real_len = ADDR_CPU_TO_DEV((uint32_t)&NETBUF_MEM_USED);
#else
        desc->real_len = 0;
#endif
        desc->buf = ADDR_CPU_TO_DEV(desc->buf);
        desc->in_use = 0;
        //RPMSG_DEVICE_TRACE(0, "%s desc:%p buf_src:%p, buf:%p", __func__, desc, desc->buf_src, desc->buf);
    }

    rpmsg_data_buf_inited = true;

    return 0;
}

static int rpmsg_os_module_init(void)
{
    INIT_LIST_HEAD(&g_received);
    rpmsg_host_dat_done_sema = osSemaphoreNew(1, 0, NULL);
    rpmsg_host_evt_done_sema = osSemaphoreNew(1, 0, NULL);

    wifi_mgmt_rx_mutex = osMutexNew(&wifi_mgmt_rx_mutex_attr);
    rpmsg_tx_mutex = osMutexNew(&rpmsg_tx_mutex_attr);
    rpmsg_mgmt_tx_mutex = osMutexNew(&rpmsg_mgmt_tx_mutex_attr);
    if (!rpmsg_host_dat_done_sema || !rpmsg_host_evt_done_sema ||
        !wifi_mgmt_rx_mutex || !rpmsg_tx_mutex || !rpmsg_mgmt_tx_mutex) {
        ASSERT(0, "create rpmsg sema/mutex failed");
        return -12;
    }

    return 0;
}

static void rpmsg_recv_from_peer(void)
{
    struct rpmsg_buf_desc *desc = NULL, *temp = NULL;
    struct list_head received_list;
    uint32_t lock;

    INIT_LIST_HEAD(&received_list);
    lock = int_lock();
    list_splice_tail_init(&g_received, &received_list);
    int_unlock(lock);

    list_for_each_entry_safe(desc, temp, &received_list, head) {
        list_del(&desc->head);
        rpmsg_device_recv_handler(desc);
    }
}

int rpmsg_send_to_peer(enum IF_RMPSG_MSG_TYPE msg,
                       uint8_t *buf,
                       uint32_t len,
                       uint32_t tmo)
{
    int ret = 0;

    if (len < RPMSG_DATA_MAX_LEN) {
        /* Take a mutex */
        osMutexAcquire(rpmsg_tx_mutex, osWaitForever);
        //RPMSG_DEVICE_TRACE(0, "%s msg:%d, len:%d", __func__, msg, len);
        ret = rpmsg_send(&wifi_dev_priv.ept, buf, len);
        //RPMSG_DEVICE_TRACE(0, "%s send ret:%d", __func__, ret);
        osMutexRelease(rpmsg_tx_mutex);
    }

    return (ret < 0);
}

int rpmsg_device_send_mgmt_to_peer(struct rpmsg_ctrl_header *ctrl_hdr, bool wait)
{
    osStatus_t status = osOK;
    int ret;
    struct rpmsg_data_header *data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    enum IF_RMPSG_MSG_TYPE msg = data_hdr->msg_type;

    status = osMutexAcquire(rpmsg_mgmt_tx_mutex, osWaitForever);
    if (status != osOK) {
       RPMSG_DEVICE_TRACE(0, "%s wait done sema err:%d", __func__, status);
    }

    ret = rpmsg_send_to_peer(msg, (uint8_t *)ctrl_hdr, RPMSG_TOTAL_HDR_LEN, IF_SEND_TMO);
    if (ret) {
        RPMSG_DEVICE_TRACE(0, "send mgmt msg %d to rpmsg host failed!", msg);
    } else if (wait) {
        wait_host_evt_recv_done(); /* waits until host get the response content. */
    }
    osMutexRelease(rpmsg_mgmt_tx_mutex);

    return ret;
}

int wait_host_data_recv_done(void)
{
    osStatus_t status = osOK;
    net_bus_wake_lock(NET_BUS_LOCK_USER_WFRP_DAT_RX);
    status = osSemaphoreAcquire(rpmsg_host_dat_done_sema, osWaitForever);
    if (status != osOK) {
       RPMSG_DEVICE_TRACE(0, "%s wait done sema err:%d", __func__, status);
    }
    net_bus_wake_unlock(NET_BUS_LOCK_USER_WFRP_DAT_RX);
    return 0;
}

int wait_host_evt_recv_done(void)
{
    osStatus_t status = osOK;
    net_bus_wake_lock(NET_BUS_LOCK_USER_WFRP_EVT_RX);
    status = osSemaphoreAcquire(rpmsg_host_evt_done_sema, osWaitForever);
    if (status != osOK) {
       RPMSG_DEVICE_TRACE(0, "%s wait done sema err:%d", __func__, status);
    }
    net_bus_wake_unlock(NET_BUS_LOCK_USER_WFRP_EVT_RX);
    return 0;
}

#ifndef WIFI_RPMSG_WAKEUP_V2
int rpmsg_device_data_tx_done(void)
{
    uint32_t lock;
    if (pdev_buf->tx_used_cnt > 0)
        pdev_buf->tx_used_cnt--;
    lock = int_lock();
    if (pdev_buf->tx_used_cnt == 0 && pdev_buf->host_ref_cnt == 0)
        net_bus_wake_unlock(NET_BUS_LOCK_USER_WFRP_DAT_TX);
    int_unlock(lock);
    return 0;
}
#endif

#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
static void rpmsg_sync_rx_done(struct rpmsg_buf_desc *desc)
{
    desc->in_use = 0;
}
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
static osMutexId_t rx_alloc_mutex;
static const osMutexAttr_t rx_alloc_mutex_attr = {
    "rx_alloc_mutex",
    osMutexPrioInherit,
    NULL,
    0
};
static uint32_t rpmsg_rx_wait_alloc_cnt = 0;

static int rpmsg_rx_alloc(void)
{
    static uint8_t rpmsg_rx_idx = 0;
    struct rpmsg_buf_desc *desc = NULL;

    desc = (struct rpmsg_buf_desc *)&pdev_buf->rpmsg_if_data_buf[rpmsg_rx_idx];
    rpmsg_device_data_buf_get(&desc->buf_src, &desc->buf, RPMSG_IF_DATA_SIZE);
    if (desc->buf_src == NULL) {
        return -1;
    }

    desc->in_use = 0;
    rpmsg_rx_idx = (rpmsg_rx_idx + 1) % RPMSG_IF_DATA_CNT;
    atomic_dec32_nz(&rpmsg_rx_wait_alloc_cnt);

    return 0;
}

static void rpmsg_rx_tryalloc(void)
{
    osMutexAcquire(rx_alloc_mutex, osWaitForever);
    if (rpmsg_rx_alloc() != 0) {
        atomic_inc32(&rpmsg_rx_wait_alloc_cnt);
    }
    osMutexRelease(rx_alloc_mutex);
}

static void rpmsg_rx_realloc(void)
{
    osMutexAcquire(rx_alloc_mutex, osWaitForever);
    while (rpmsg_rx_wait_alloc_cnt > 0) {
        if (rpmsg_rx_alloc() != 0)
            break;
    }
    osMutexRelease(rx_alloc_mutex);
}

void rpmsg_rx_realloc_when_tx_done(void)
{
    if (rpmsg_rx_wait_alloc_cnt > 0) {
        rpmsg_rx_realloc();
    }

#ifndef WIFI_RPMSG_WAKEUP_V2
    rpmsg_device_data_tx_done();
#endif
}

static void rpmsg_rx_prealloc_init(void)
{
    rx_alloc_mutex = osMutexNew(&rx_alloc_mutex_attr);
    if (!rx_alloc_mutex) {
        ASSERT(0, "create rx alloc mutex failed");
    }
}

POSSIBLY_UNUSED static void rpmsg_rx_prealloc_deinit(void)
{
    osMutexDelete(rx_alloc_mutex);
}
#elif defined(WIFI_RPMSG_ASYNC_RX_ALLOC)
static osThreadId rpmsg_rx_alloc_thread_id = NULL;
static osSemaphoreId rpmsg_rx_alloc_wait_sem = NULL;
static uint32_t rpmsg_rx_wait_alloc_cnt = 0;
static uint8_t rpmsg_rx_idx = 0;
osSemaphoreDef(rpmsg_rx_alloc_wait);
void rpmsg_async_rx_alloc(void)
{
    atomic_inc32(&rpmsg_rx_wait_alloc_cnt);
    osSemaphoreRelease(rpmsg_rx_alloc_wait_sem);
}

static void rpmsg_rx_alloc_thread(const void *argument)
{
    struct rpmsg_buf_desc *desc = NULL;

    while (1) {
        osSemaphoreWait(rpmsg_rx_alloc_wait_sem, osWaitForever);
        while (rpmsg_rx_wait_alloc_cnt) {
            desc = (struct rpmsg_buf_desc *)&pdev_buf->rpmsg_if_data_buf[rpmsg_rx_idx];
            rpmsg_device_data_buf_get(&desc->buf_src, &desc->buf, RPMSG_IF_DATA_SIZE);
            if (desc->buf_src == NULL) {
                osDelay(5);
                continue;
            } else {
                desc->in_use = 0;
                atomic_dec32(&rpmsg_rx_wait_alloc_cnt);
                rpmsg_rx_idx = (rpmsg_rx_idx + 1) % RPMSG_IF_DATA_CNT;
            }
        }
    }
}
osThreadDef(rpmsg_rx_alloc_thread, osPriorityRealtime, 1, 4096, "rpmsg_rx_alloc_thread");

static void rpmsg_async_rx_alloc_init(void)
{
    rpmsg_rx_alloc_wait_sem = osSemaphoreCreate(osSemaphore(rpmsg_rx_alloc_wait), 0);
    if (rpmsg_rx_alloc_wait_sem == NULL) {
        RPMSG_DEVICE_TRACE(0, "create rpmsg_rx_alloc_wait_sem failed!\n");
    }
    rpmsg_rx_alloc_thread_id = osThreadCreate(osThread(rpmsg_rx_alloc_thread), NULL);
    if (rpmsg_rx_alloc_thread_id == NULL) {
        RPMSG_DEVICE_TRACE(0, "create rpmsg_rx_alloc_thread failed!\n");
        osSemaphoreDelete(rpmsg_rx_alloc_wait_sem);
        rpmsg_rx_alloc_wait_sem = NULL;
    }
}

POSSIBLY_UNUSED static void rpmsg_async_rx_alloc_deinit(void)
{
    if (rpmsg_rx_alloc_thread_id != NULL) {
        osThreadTerminate(rpmsg_rx_alloc_thread_id);
        rpmsg_rx_alloc_thread_id = NULL;
        osSemaphoreDelete(rpmsg_rx_alloc_wait_sem);
        rpmsg_rx_alloc_wait_sem = NULL;
    }
}
#else
static void rpmsg_sync_rx_alloc(struct rpmsg_buf_desc *desc)
{
    rpmsg_device_data_buf_get(&desc->buf_src, &desc->buf, RPMSG_IF_DATA_SIZE);
    if (desc->buf_src != NULL) {
        desc->in_use = 0;
    } else {
        RPMSG_DEVICE_TRACE(0, "%s get data buf failed! idx:%d", __func__, desc->buf_idx);
    }
}
#endif

static struct rpmsg_data_header *rpmsg_device_get_data_hdr(struct rpmsg_buf_desc *sd_desc)
{
     struct rpmsg_data_header *data_hdr = NULL;

    if (sd_desc->buf_type == BUF_TYPE_DATA) {
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
        data_hdr = (struct rpmsg_data_header *)ADDR_DEV_TO_CPU(sd_desc->buf);

        /* Need convert when netbuf is from the device */
        if (data_hdr->ctrl_type == IF_RMPSG_DATA_HDR_CTRL_TYPE_TX_REUSE_RX_BUF ||
            data_hdr->ctrl_type == IF_RMPSG_DATA_HDR_CTRL_TYPE_FREE_RX_BUF) {
            sd_desc->buf_src = ADDR_DEV_TO_CPU(sd_desc->buf_src);
        }
#else
        data_hdr = (struct rpmsg_data_header *)(sd_desc->buf + RPMSG_IF_DATA_SIZE - RPMSG_DATA_HEADER_LEN);
#endif
    } else if ((sd_desc->buf_type == BUF_TYPE_MGMT)) {
        data_hdr = (struct rpmsg_data_header *)(sd_desc->buf + RPMSG_CTRL_HDR_LEN);
    } else {
        RPMSG_DEVICE_TRACE(0, "Invalid msg type(%d) from host!!!", sd_desc->buf_type);
    }

    return data_hdr;
}

static void rpmsg_buf_recycle(struct rpmsg_buf_desc *sd_desc)
{
#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
    rpmsg_sync_rx_done(sd_desc);
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
    rpmsg_rx_tryalloc();
#elif defined(WIFI_RPMSG_ASYNC_RX_ALLOC)
    rpmsg_async_rx_alloc();
#else
    rpmsg_sync_rx_alloc(sd_desc);
#endif
}

static int rpmsg_device_recv_handler(struct rpmsg_buf_desc *sd_desc)
{
    struct rpmsg_data_header *data_hdr = rpmsg_device_get_data_hdr(sd_desc);
    uint16_t len = 0;
    enum IF_RMPSG_MSG_TYPE msg = IF_RMPSG_MSG_LAST;

    //RPMSG_DEVICE_TRACE(0, "%s sd_desc:%p, idx:%d", __func__, sd_desc, sd_desc->buf_idx);
    if (sd_desc->buf_type == BUF_TYPE_DATA) {
#ifndef WIFI_RPMSG_WAKEUP_V2
        pdev_buf->tx_used_cnt++;
#endif
        msg = data_hdr->msg_type;
        len = data_hdr->msg_len;
        /* Data type process */
        if (msg < IF_RMPSG_MGMT_FIRST && msg >= IF_RMPSG_DEV_STATION) {
            if (wifi_recv_handler_cb != NULL) {
                wifi_recv_handler_cb(msg, sd_desc->buf_src, len);
            }
            rpmsg_buf_recycle(sd_desc);
#ifndef WIFI_RPMSG_WAKEUP_V2
            rpmsg_device_data_tx_done();
#endif
        } else {
            RPMSG_DEVICE_TRACE(0, "Invalid msg(%d) from host!!!", msg);
        }
    } else if ((sd_desc->buf_type == BUF_TYPE_MGMT)) {
        msg = data_hdr->msg_type;
        len = data_hdr->msg_len;
        /* Mangement type process */
        if (msg > IF_RMPSG_WIFI_MGMT_FIRST && msg < IF_RMPSG_WIFI_MGMT_LAST) {
            osMutexAcquire(wifi_mgmt_rx_mutex, osWaitForever);
            wifi_rx_buf_desc = sd_desc;
            osSignalSet(device_wifi_rx_tid, SIGNAL_RPMSG_DEVICE_WIFI_RX_RECV_WIFI_MGMT);
            osMutexRelease(wifi_mgmt_rx_mutex);
        } else {
            RPMSG_DEVICE_TRACE(0, "Invalid wifi mgmt msg(%d) from host!!!", msg);
        }
    }

    return 0;
}

static int rpmsg_device_is_ready(void)
{
    uint8_t req[RPMSG_TOTAL_HDR_LEN] = {0};
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)req;
    struct rpmsg_data_header *data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);

    rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
    rpmsg_data_header_fill(IF_RMPSG_MGMT_DEVICE_READY, 0, data_hdr, (uint8_t *)pdev_buf);

    return rpmsg_device_send_mgmt_to_peer(ctrl_hdr, false);
}

static int rpmsg_device_pre_init(void)
{
    static int pre_init = 0;

    if (pre_init == 0) {
        RPMSG_DEVICE_TRACE(0, "%s, alloc resource", __func__);
        wifi_rpmsg_mem = multi_heap_register((void *)(WIFI_HAL_RPMSG_RAM_BASE), WIFI_HAL_RPMSG_RAM_SIZE);
        pdev_buf = multi_heap_malloc(wifi_rpmsg_mem, sizeof(*pdev_buf));
        if (pdev_buf == NULL) {
            RPMSG_DEVICE_TRACE(0, "%s malloc pdev_buf failed!", __func__);
            return pre_init;
        }
        rpmsg_mgmt_buff_init();
#if defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
        rpmsg_rx_prealloc_init();
#elif defined(WIFI_RPMSG_ASYNC_RX_ALLOC)
        rpmsg_async_rx_alloc_init();
#endif
#ifndef WIFI_RPMSG_WAKEUP_V2
        pdev_buf->tx_used_cnt = 0;
        pdev_buf->host_ref_cnt = 0;
#endif
        /* notice the host that rpmsg device is ready; */
        rpmsg_device_is_ready();

        pre_init = 1;
    }

    return pre_init;
}

static void rpmsg_device_msg_proc_thread(void *argument)
{
    osEvent evt;

    rpmsg_os_module_init();

    for(;;) {
        evt = osSignalWait(0, osWaitForever);
        if (evt.status == osEventSignal) {
            if (evt.value.signals & SIGNAL_RPMSG_DEVICE_MSG_PROC_RECV_DATA) {
                rpmsg_recv_from_peer();
            }
        }
    }
}

static void rpmsg_device_wifi_rx_thread(void *argument)
{
    struct rpmsg_data_header *hdr = NULL;
    uint16_t len = 0;
    enum IF_RMPSG_MSG_TYPE msg;
    osEvent evt;

    rpmsg_device_wifi_handle_reg(wifi_device_rpmsg_recv_handler);

    while(1) {
        evt = osSignalWait(0, osWaitForever);
        if (evt.status == osEventSignal) {
            if (evt.value.signals & SIGNAL_RPMSG_DEVICE_WIFI_RX_RECV_WIFI_MGMT) {
                osMutexAcquire(wifi_mgmt_rx_mutex, osWaitForever);
                if (wifi_rx_buf_desc && wifi_rx_buf_desc->buf) {
                    hdr = (struct rpmsg_data_header *)(wifi_rx_buf_desc->buf + RPMSG_CTRL_HDR_LEN);
                    msg = hdr->msg_type;
                    len = hdr->msg_len;
                    //RPMSG_DEVICE_TRACE(0, "%s desc:%p, idx:%d, msg:%d hdlr", __func__, wifi_rx_buf_desc, wifi_rx_buf_desc->buf_idx, msg);
                    if (wifi_recv_handler_cb != NULL) {
                        wifi_recv_handler_cb(msg, wifi_rx_buf_desc->buf_src, len);
                    }
                    //RPMSG_DEVICE_TRACE(0, "%s desc:%p, idx:%d, msg:%d done", __func__, wifi_rx_buf_desc, wifi_rx_buf_desc->buf_idx, msg);
                    wifi_rx_buf_desc->in_use = 0;
                    wifi_rx_buf_desc = NULL;
                } else {
                    RPMSG_DEVICE_TRACE(0, "wifi_rx_buf_desc is null, beware of overwriting!!");
                }
                osMutexRelease(wifi_mgmt_rx_mutex);
            } else if (evt.value.signals & SIGNAL_RPMSG_DEVICE_WIFI_RPMSG_EPT_READY) {
                rpmsg_device_pre_init();
            }
        }
    }
}

int rpmsg_device_main(void)
{
    device_msg_proc_tid = osThreadNew(rpmsg_device_msg_proc_thread, NULL,
                                          &rpmsg_device_msg_proc_thread_attr);
    ASSERT(device_msg_proc_tid, "create rpmsg_device_msg_proc_thread failed!");

    device_wifi_rx_tid = osThreadNew(rpmsg_device_wifi_rx_thread, NULL,
                                           &rpmsg_device_wifi_rx_thread_attr);
    ASSERT(device_wifi_rx_tid, "create rpmsg_device_wifi_rx_thread failed!");

    return 0;
}

/**
 *   ept_cb is the openamp rx callback, it's just like the ipc
 * callback we normally use.
 */
static int wifi_device_rpmsg_ept_cb(struct rpmsg_endpoint *ept,
                                    void *data, size_t len,
                                    uint32_t src, void *priv)
{
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)data;
    struct rpmsg_data_header *hdr;
    struct rpmsg_buf_desc *desc;
    uint32_t lock;

    ASSERT(rpmsg_ctrl_header_is_valid(ctrl_hdr),
           "Invalid ctrl_hdr param.type:%d,len:%d",
           ctrl_hdr->type, ctrl_hdr->len);

    switch(ctrl_hdr->type) {
        case IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND:
        case IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND:
            hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
            do {
                /* Add data to the processing list */
                desc = (struct rpmsg_buf_desc *)ADDR_DEV_TO_CPU(hdr->payload_addr);
                desc->real_len = hdr->msg_len;
                lock = int_lock();
                list_add_tail(&desc->head, &g_received);
                int_unlock(lock);

                /* Disaggregation data sequentially */
                ctrl_hdr->len -= RPMSG_DATA_HEADER_LEN;
                hdr += 1;
            } while(ctrl_hdr->len > 0);
            osSignalSet(device_msg_proc_tid, SIGNAL_RPMSG_DEVICE_MSG_PROC_RECV_DATA);
            break;

        case IF_RPMSG_CTRL_HDR_TYPE_DATA_DONE:
            osSemaphoreRelease(rpmsg_host_dat_done_sema);
            break;

        case IF_RPMSG_CTRL_HDR_TYPE_EVT_DONE:
            osSemaphoreRelease(rpmsg_host_evt_done_sema);
            break;

        case IF_RPMSG_CTRL_HDR_TYPE_WAKEUP_TX:
            net_bus_wake_lock(NET_BUS_LOCK_USER_WFRP_DAT_TX);
            break;

        case IF_RPMSG_CTRL_HDR_TYPE_SLEEP_TX:
            net_bus_wake_unlock(NET_BUS_LOCK_USER_WFRP_DAT_TX);
            break;
    }

    return 0;
}

#ifdef WIFI_RPMSG_MASTER
/**
 *   When client ept destoried, servere will get ept unbind message,
 * so just destory ept, delete node and release resource
 */
static void wifi_device_rpmsg_unbind(struct rpmsg_endpoint *ept)
{
    rpmsg_destroy_ept(ept);
}

/**
 *   After match return `true`, server will create the ept that has
 * the same name with client.
 */
static void wifi_device_rpmsg_bind(struct rpmsg_device *rdev,
                                   void *priv_, const char *name,
                                   uint32_t dest)
{
    struct wifi_dev_rpmsg_t *hdlr = priv_;

    hdlr->ept.priv = hdlr;
    rpmsg_create_ept(&hdlr->ept, rdev, RPMSG_WIFI_ENDPNT_NAME,
                     RPMSG_ADDR_ANY, dest,
                     wifi_device_rpmsg_ept_cb,
                     wifi_device_rpmsg_unbind);
    RPMSG_DEVICE_TRACE(0, "### wifi_host_rpmsg_bind success name/%s", name);
}

/**
 *   Before ept bind in server, openamp need to
 * match ept name for make sure bind is right.
 */
static bool wifi_device_rpmsg_match(struct rpmsg_device *rdev,
                                    void *priv_, const char *name,
                                    uint32_t dest)
{
    return !strcmp(name, RPMSG_WIFI_ENDPNT_NAME);
}
#else
/**
 *   Client will invoke this function to create a ept at first.
 */
static void wifi_device_rpmsg_created(struct rpmsg_device *rdev,
                                   void *priv)
{
    struct wifi_dev_rpmsg_t *hdlr     = priv;

    hdlr->ept.priv = hdlr;

    if (strcmp(TO_STRING(RPMSG_WIFI_SERVER_NAME), rpmsg_get_cpuname(rdev)) == 0) {
        rpmsg_create_ept(&hdlr->ept, rdev, RPMSG_WIFI_ENDPNT_NAME,
                         RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
                         wifi_device_rpmsg_ept_cb, NULL);
    }
}

/**
 *   Client will invoke this function when unregister callback
 */
static void wifi_device_rpmsg_destroy(struct rpmsg_device *rdev,
                                   void *priv)
{
    struct wifi_dev_rpmsg_t *hdlr = priv;

    rpmsg_destroy_ept(&hdlr->ept);
}
#endif

void wifi_device_rpmsg_main(void)
{
    struct wifi_dev_rpmsg_t *hdlr = &wifi_dev_priv;

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, NET_HIGHEST_FREQ);
#if !defined(NUTTX_BUILD)
    bes_rpchan_start(HAL_RMT_IPC_CORE_MCU);
#endif
    rpmsg_device_main();
    /* rpmsg client register */
#ifdef WIFI_RPMSG_MASTER
    rpmsg_register_callback(&wifi_dev_priv,
                            NULL,
                            NULL,
                            wifi_device_rpmsg_match,
                            wifi_device_rpmsg_bind);
#else
    rpmsg_register_callback(&wifi_dev_priv,
                            wifi_device_rpmsg_created,
                            wifi_device_rpmsg_destroy,
                            NULL,
                            NULL);
#endif
    while (!is_rpmsg_ept_ready(&hdlr->ept)) {
        osDelay(10);
    }
    RPMSG_DEVICE_TRACE(0, RPMSG_WIFI_ENDPNT_NAME "ready");
    osSignalSet(device_wifi_rx_tid, SIGNAL_RPMSG_DEVICE_WIFI_RPMSG_EPT_READY);
}
