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
#include <stdlib.h>
#include "hal_timer.h"
#include "hal_location.h"
#include "net_debug.h"
#include "bwifi_hal.h"
#include "cmsis_os.h"
#include "rpmsg_host_adapter.h"
#include "rtos_rpmsg_msg.h"
#include "wifi_drv.h"
#include "atomic.h"

#define WIFI_RPMSG_MGMT_BUF_SIZE            (512)
#define WIFI_RPMSG_MGMT_PENDING_CNT_MSK     (0x3FFFFFFF)
#define WIFI_RPMSG_EXITING                  (1<<30)
#define WIFI_RPMSG_EXITED                   (1<<31)

static eth_input_handler     eth_input_hook = NULL;
static evt_recv_handler      evt_recv_hook = NULL;
#ifdef __SNIFFER_MODE__
static sniffer_input_handler sniffer_handler_hook = NULL;
#endif

struct mgmt_buff_s {
    uint8_t data[HOST_MGMT_SIZE];
    uint32_t len;
    enum IF_RMPSG_MSG_TYPE msg;
};
/* only one mgmt message is allowed at same time */
#if defined(PSRAM_ENABLE) && defined(DEFAULT_BSS_IN_PSRAM)
PSRAM_NC_BSS_LOC static struct mgmt_buff_s mgmt_buff;
#else
SYNC_FLAGS_LOC static struct mgmt_buff_s mgmt_buff;
#endif
static osSemaphoreId_t wifi_mgmt_sema;
static osMutexId_t     wifi_mgmt_mutex;
const osMutexAttr_t    wifi_mgmt_mutex_attr = {
    "wifi_mgmt_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static bool rf_test_flag = false;
static uint32_t wifi_rpmsg_status = 0;

static void wifi_rpmsg_unmark_pending(void)
{
    uint32_t old_val = 0;

    /* Get current wifi_rpmsg_status value */
    old_val = atomic_dec32(&wifi_rpmsg_status);
    old_val -= 1;

    /* Release wifi_mgmt_sema if current thread is the last one that send wifi mgmt rpmsg */
    if (old_val == WIFI_RPMSG_EXITING) {
        if (wifi_mgmt_sema) {
            osSemaphoreRelease(wifi_mgmt_sema);
        }
    }
}

static bool wifi_rpmsg_mark_pending(enum IF_RMPSG_MSG_TYPE msg)
{
    bool allow = false;
    uint32_t old_val = 0;

    /*
     * Check if wifi is closing or already closed.
     * If it is, do not allow sending messages anymore
     */
    old_val = atomic_inc32(&wifi_rpmsg_status);
    if ((old_val & WIFI_RPMSG_EXITING) == 0) {
        allow = true;
    }

    /* Mark wifi is closing */
    if (msg == IF_RMPSG_MGMT_NET_DEINIT) {
        atomic_set32(&wifi_rpmsg_status, WIFI_RPMSG_EXITING);
    }

    return allow;
}

static void wifi_rpmsg_wait_end(void)
{
    /* Wait other threads finish wifi mgmt rpmsg sending */
    while (wifi_rpmsg_status & WIFI_RPMSG_MGMT_PENDING_CNT_MSK) {
        osSemaphoreAcquire(wifi_mgmt_sema, osWaitForever);
    }

    /* Mark wifi is closed */
    atomic_set32(&wifi_rpmsg_status, WIFI_RPMSG_EXITED);
}

static void wifi_host_rpmsg_recv_handler(uint8_t msg, uint8_t *buf, int len)
{
    enum IF_RMPSG_MSG_TYPE msg_type = (enum IF_RMPSG_MSG_TYPE)msg;

    //RPMSG_HOST_TRACE(0, "%s msg:%d, len:%u", __func__, msg, len);
    if (msg_type >= IF_RMPSG_DEV_STATION && msg_type <= IF_RMPSG_DEV_P2P) {
        if (eth_input_hook != NULL) {
            eth_input_hook(msg_type, buf, len);
        }
    } else if (msg_type > IF_RMPSG_WIFI_MGMT_FIRST && msg_type < IF_RMPSG_MGMT_EVENT_UPLOAD) {
        buf = buf + RPMSG_TOTAL_HDR_LEN;
        mgmt_buff.len = len;
        mgmt_buff.msg = msg_type;
        memcpy(mgmt_buff.data, buf, len);
        osSemaphoreRelease(wifi_mgmt_sema);
    } else if (msg_type == IF_RMPSG_MGMT_EVENT_UPLOAD) {
        buf = buf + RPMSG_TOTAL_HDR_LEN;
        if (evt_recv_hook != NULL) {
            evt_recv_hook((BWIFI_SYSTEM_EVENT_T *)buf);
        }
    } else if (msg_type == IF_RMPSG_MGMT_SNIFFER) {
        buf = buf + RPMSG_TOTAL_HDR_LEN;
#ifdef __SNIFFER_MODE__
        int singal = atoi((const char *)(buf + len - SNIFFER_SINGAL_OFFSET));
        uint8_t *buff = buf;

        if (sniffer_handler_hook != NULL) {
            sniffer_handler_hook(buff, len - SNIFFER_SINGAL_OFFSET, singal);
        }
#endif
    }
}

extern struct rpmsg_if_buf *wifi_dev_buf;

/*
 * Send a MGMT message to rpmsg device to call a bwifi application interface;
 * and return the excute result back;
 * msg     :message to send
 * req     :application data to be sent;
 * req_len :length of data to be sent;
 * rsp     :pointer to receiver buffer to hold the response application data;
 * rsp_len :response data's length
 * retu    :return value of the remote function's
 * retu_len:length of the return value of the remote function's
 */
static int wifi_send_rpmsg_mgmt(enum IF_RMPSG_MSG_TYPE msg,
                                void *req,
                                int req_len,
                                void *rsp,
                                int *rsp_len,
                                void *retu,
                                int *retu_len)
{
    int ret = 0, hd_len = (RPMSG_LOCAL_RESP_LEN + RPMSG_LOCAL_RETU_LEN);
    osStatus_t status = osOK;
    struct rpmsg_buf_desc *desc = NULL;
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;
    static uint8_t idx = 0;

    //RPMSG_HOST_TRACE(0, "%s msg:%d, req_len:%d, idx:%d", __func__, msg, req_len, idx);

    if (wifi_dev_buf == NULL) {
        RPMSG_HOST_TRACE(0, "%s msg:%d dropped, device is not ready!", __func__, msg);
        return -1;
    }

    /* Prevent sending wifi mgmt rpmsg during wifi closed */
    if (!wifi_rpmsg_mark_pending(msg)) {
        RPMSG_HOST_TRACE(0, "%s msg:%d dropped, rpmsg is not ready", __func__, msg);
        wifi_rpmsg_unmark_pending();
        return -2;
    }

    status = osMutexAcquire(wifi_mgmt_mutex, osWaitForever);
    if (status != osOK) {
        RPMSG_HOST_TRACE(0, "%s msg:%d dropped, acquire mutex err:%d", __func__, msg, status);
        wifi_rpmsg_unmark_pending();
        return -3;
    }

    if ((msg != IF_RMPSG_MGMT_NET_DEINIT) &&
        (wifi_rpmsg_status & WIFI_RPMSG_EXITING) != 0) {
        RPMSG_HOST_TRACE(0, "%s msg:%d dropped, wifi already deinited", __func__, msg);
        osMutexRelease(wifi_mgmt_mutex);
        wifi_rpmsg_unmark_pending();
        return -4;
    }

    desc = (struct rpmsg_buf_desc *)&wifi_dev_buf->rpmsg_if_mgmt_buf[idx];
    if (!desc->in_use) {
        desc->in_use = 1;
        desc->buf_type = BUF_TYPE_MGMT;
        desc->buf_idx = idx;
        idx = (idx + 1) % RPMSG_IF_MGMT_CNT;
        ctrl_hdr = (struct rpmsg_ctrl_header *)desc->buf;
        data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
        rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND, RPMSG_DATA_HEADER_LEN);
        data_hdr->msg_type = msg;
        data_hdr->ctrl_type = IF_RMPSG_DATA_HDR_CTRL_TYPE_UNUSED;
        data_hdr->msg_len = req_len;
        data_hdr->payload_addr = (uint32_t)desc;
        memcpy(desc->buf + RPMSG_TOTAL_HDR_LEN, req, req_len);
    } else {
        RPMSG_HOST_TRACE(0, "%s msg:%d dropped, desc[%d] is in use!", __func__, msg, idx);
        osMutexRelease(wifi_mgmt_mutex);
        wifi_rpmsg_unmark_pending();
        return -5;
    }

    ret = rpmsg_host_send_wifi_mgmt((uint8_t)msg, (void *)ctrl_hdr, RPMSG_TOTAL_HDR_LEN);
    if (!ret) {
        status = osSemaphoreAcquire(wifi_mgmt_sema, IF_SEND_TMO);
        if (status == osOK) {
            if (msg == mgmt_buff.msg) {
                /* The last RPMSG_LOCAL_RETU_LEN bytes is assumed to hold the
                 * return value of the remote function's.
                 */
                if (retu && retu_len) {
                    memcpy(retu, mgmt_buff.data + RPMSG_LOCAL_RESP_LEN, RPMSG_LOCAL_RETU_LEN);
                    *retu_len = RPMSG_LOCAL_RETU_LEN;
                }

                if (rsp && rsp_len) {
                    memcpy(rsp_len, mgmt_buff.data, RPMSG_LOCAL_RESP_LEN);
                    memcpy(rsp, mgmt_buff.data + hd_len, *rsp_len);
                }
                /* clear mgmt_buff for next use; */
                memset(mgmt_buff.data, 0, HOST_MGMT_SIZE);
                mgmt_buff.len = 0;
                mgmt_buff.msg = IF_RMPSG_MSG_LAST;
            } else {
                RPMSG_HOST_TRACE(0, "%s r-msg:%d mismatch with s-msg:%d", __func__, mgmt_buff.msg, msg);
            }
        } else {
            RPMSG_HOST_TRACE(0, "%s msg:%d, wait sema err:%d", __func__, msg, status);
            ret = status;
        }
    } else {
        RPMSG_HOST_TRACE(0, "%s msg:%d send failed! ret:%d", __func__, msg, ret);
    }

    osMutexRelease(wifi_mgmt_mutex);
    wifi_rpmsg_unmark_pending();

    return ret;
}

int wifi_hal_add_network(struct bwifi_network_config *config)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(struct bwifi_network_config);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_ADD_NETWORK,
                              config,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_modify_network(struct bwifi_config_item *item)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(struct bwifi_config_item);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_MODIFY_NETWORK,
                              item,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_count_networks(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_CNT_NETWORK,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_networks(struct bwifi_network_info *network, int count)
{
    int ret, retu = -1, retu_len, para_len, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_NETWORK,
                              &count,
                              para_len,
                              network,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_del_network(struct bwifi_network_config *config)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    if (config) {
        para_len = sizeof(struct bwifi_network_config);
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DEL_NETWORK,
                                  config,
                                  para_len,
                                  &rsp,
                                  &rsp_len,
                                  &retu,
                                  &retu_len);
    } else {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DEL_NETWORK,
                                  PADDING_NULL,
                                  PADDING_LEN,
                                  &rsp,
                                  &rsp_len,
                                  &retu,
                                  &retu_len);
    }

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_enable_network(int nid)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_EN_NETWORK,
                              &nid,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_disable_network(int nid)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DIS_NETWORK,
                              &nid,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_scan(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SCAN,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_config_scan(struct bwifi_scan_config *scan_config)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;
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
    } cfg_scan;

    memset(&cfg_scan, 0, sizeof(struct cfg_scan));

    /* Only support scan one ssid at a time. */
    if (scan_config->ssids) {
        cfg_scan.ssid_len = scan_config->ssids->ssid_len;
        memcpy(cfg_scan.ssid, scan_config->ssids->ssid, cfg_scan.ssid_len);
    }
    if (scan_config->channels) {
        memcpy(cfg_scan.channels, scan_config->channels, sizeof(cfg_scan.channels) - 1);
    }
    if (scan_config->channels_6g) {
        memcpy(cfg_scan.channels_6g, scan_config->channels_6g, sizeof(cfg_scan.channels_6g) - 1);
    }

    cfg_scan.band = scan_config->band;
    cfg_scan.passive = scan_config->passive;
    cfg_scan.max_probes = scan_config->max_probes;
    cfg_scan.duration_ms = scan_config->duration_ms;

    para_len = sizeof(struct cfg_scan);

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_CFG_SCAN,
                              &cfg_scan,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_scan_result(struct bwifi_bss_info *result, int count)
{
    int ret, retu = -1, retu_len, para_len, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_SCAN_RES,
                              &count,
                              para_len,
                              result,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_flush_scan_result(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_FLUSH_SCAN_RES,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_connect(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_CONN,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_wps_bss_find(struct bwifi_bss_info *bss)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(struct bwifi_bss_info);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_WPS_WILD_OK,
                              bss,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_wps_connect(uint8_t *bssid)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = 6;
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_WPS_PBC,
                              bssid,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_disconnect(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DISC,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_current_ssid(uint8_t *ssid, uint8_t *ssid_len)
{
    int ret, retu = -1, retu_len, rsp_len = -1;
    struct bwifi_ssid ssid_param = {0};

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_SSID,
                              PADDING_NULL,
                              PADDING_LEN,
                              &ssid_param,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    *ssid_len = ssid_param.ssid_len;
    if (ssid_param.ssid_len) {
        memcpy(ssid, ssid_param.ssid, ssid_param.ssid_len);
    }

    return retu;
}

int wifi_hal_get_current_bssid(uint8_t *bssid)
{
    int ret, retu = -1, retu_len, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_BSSID,
                              PADDING_NULL,
                              PADDING_LEN,
                              bssid,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_dev_mac(uint8_t iftype, uint8_t *addr)
{
    int ret, retu = -1, retu_len, rsp_len = -1;
    int para_len = sizeof(uint8_t);

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_MAC,
                              &iftype,
                              para_len,
                              addr,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_current_rate(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_CURR_RATE,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_station_linkinfo(uint8_t *mac_addr, bwifi_station_linkinfo *info)
{
    int ret, retu = -1, retu_len, rsp_len = -1;
    uint8_t addr[ETH_ALEN] = {0};

    if (mac_addr)
        memcpy(addr, mac_addr, ETH_ALEN);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_LINKINFO,
                              addr,
                              ETH_ALEN,
                              info,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int8_t wifi_hal_get_current_rssi(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_RSSI,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return (int8_t)retu;
}

int wifi_hal_set_ifa_ip(uint8_t iftype, uint32_t *ip)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32], req_len;

    memset(req, 0, sizeof(req));
    req[0] = 4; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = 3 * sizeof(uint32_t);
    memcpy(&req[3], &iftype, req[1]);
    memcpy(&req[3] + req[1], ip, req[2]);
    req_len = 3 + req[1] + req[2];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_IFA_ADDR,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_work_channel_notify(uint8_t ch)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(uint8_t);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_WORK_CHANNEL,
                              &ch,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_traffic_stat_en(uint8_t en, uint8_t interval_sec)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32], req_len;

    memset(req, 0, sizeof(req));
    req[0] = 2; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(uint8_t);
    memcpy(&req[3], &en, req[1]);
    memcpy(&req[3] + req[1], &interval_sec, req[2]);
    req_len = 3 + req[1] + req[2];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_STAT_EN,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_traffic_stat_get(bwifi_trans_stat *stat, uint8_t clear)
{
    int ret, retu = -1, retu_len, para_len, rsp_len = -1;

    para_len = sizeof(uint8_t);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_STAT_GET,
                              &clear,
                              para_len,
                              stat,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_init(uint8_t flag)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    wifi_platform_init();

    // reset wifi rpmsg record status
    wifi_rpmsg_status = 0;

    // reg sdio host handler cb
    rpmsg_host_wifi_handle_reg(wifi_host_rpmsg_recv_handler);

    wifi_mgmt_sema = osSemaphoreNew(1, 0, NULL);
    wifi_mgmt_mutex = osMutexNew(&wifi_mgmt_mutex_attr);
    if (!wifi_mgmt_sema || !wifi_mgmt_mutex) {
        TRACE(0, "%s create semaphore or mutex failed!", __func__);
        return -1;
    }

    para_len = sizeof(uint8_t);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_NET_INIT,
                              &flag,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    TRACE(0, "%s rsp:%d", __func__, rsp);
    if (rsp == WIFI_ENTER_RF_TEST_MODE) {
        rf_test_flag = true;
    }

    return retu;
}

int wifi_hal_deinit(uint8_t flag)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_NET_DEINIT,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    /* In case that any other thread is using the mutex and waiting for semaphore */
    wifi_rpmsg_wait_end();

    if (wifi_mgmt_sema) {
        osSemaphoreDelete(wifi_mgmt_sema);
        wifi_mgmt_sema = NULL;
    }

    if (wifi_mgmt_mutex) {
        osMutexDelete(wifi_mgmt_mutex);
        wifi_mgmt_mutex = NULL;
    }

    if (ret || retu_len == -1) {
        retu = -1;
    }

    wifi_platform_deinit();
    return retu;
}

int wifi_hal_ps_mode_set(uint8_t iftype, uint8_t ps)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    uint8_t req[16] = {0}, req_len = 0;

    req[0] = 2; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(uint8_t);
    memcpy(&req[3], &iftype, req[1]);
    memcpy(&req[3] + req[1], &ps, req[2]);
    req_len = 3 + req[1] + req[2];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_PS,
                              &req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

#ifdef __AP_MODE__
int wifi_hal_softap_start(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_UP,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_softap_stop(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_DOWN,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_softap_config_set(struct bwifi_ap_info *info)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(struct bwifi_ap_info);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_CFG,
                              info,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_softap_peer_num_set(int num)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_SET_STA_NUM,
                              &num,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_softap_vendor_elements_set(const uint8_t *ie, size_t ie_len)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    int dynamic_len = (3 + ie_len + sizeof(size_t));
    uint8_t *req = NULL, req_len;

    req = malloc(dynamic_len);
    if (req) {
        memset(req, 0, dynamic_len);
        req[0] = 2; /* total parameter's number */
        req[1] = ie_len;
        req[2] = sizeof(size_t);
        memcpy(&req[3], ie, req[1]);
        memcpy(&req[3] + req[1], &ie_len, req[2]);
        req_len = 3 + req[1] + req[2];
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_ADD_VENDOR_IE,
                                  req,
                                  req_len,
                                  &rsp,
                                  &rsp_len,
                                  &retu,
                                  &retu_len);

        if (ret || retu_len == -1) {
            retu = -1;
        }

        free(req);
        req = NULL;
    }

    return retu;
}

int wifi_hal_softap_disconnect_sta(uint8_t *ucMac)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_DISCONN_STA,
                              ucMac,
                              sizeof(uint8_t) * ETH_ALEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_softap_peer_query(struct bwifi_mac_addr *mac_list, int count)
{
    int ret, retu = -1, retu_len, para_len, rsp_len = -1;

    para_len = sizeof(int);
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_AP_GET_STA_INFO,
                              &count,
                              para_len,
                              mac_list,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

int wifi_hal_channel_switch(uint8_t iftype, uint8_t channel, uint8_t bandwidth,
                            uint8_t csa_count, uint8_t is_6ghz)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32], req_len;

    memset(req, 0, sizeof(req));
    req[0] = 5; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(uint8_t);
    req[3] = sizeof(uint8_t);
    req[4] = sizeof(uint8_t);
    req[5] = sizeof(uint8_t);
    memcpy(&req[5], &iftype, req[1]);
    memcpy(&req[5] + req[1], &channel, req[2]);
    memcpy(&req[5] + req[1] + req[2], &bandwidth, req[3]);
    memcpy(&req[5] + req[1] + req[2] + req[3], &csa_count, req[4]);
    memcpy(&req[5] + req[1] + req[2] + req[3] + req[4], &is_6ghz, req[5]);
    req_len = 6 + req[1] + req[2] + req[3] + req[4] + req[5];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SW_CH,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_set_country_code(char *country)
{
    int ret, retu = -1, retu_len, para_len, rsp, rsp_len = -1;

    para_len = strlen(country) + 1;
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SET_COUNTRY,
                              country,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_country_code(char *country)
{
    int ret, retu = -1, retu_len, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_COUNTRY,
                              PADDING_NULL,
                              PADDING_LEN,
                              country,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_set_wpa_log_level(char *level)
{
    int ret, retu = -1, retu_len, rsp, rsp_len, para_len = -1;

    para_len = strlen(level) + 1;
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_WPA_LOG,
                              level,
                              para_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_set_probe_req_filter(uint8_t enable)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_PROBE_REQ_FILTER,
                              &enable,
                              sizeof(enable),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_send_mgmt_frame(uint8_t iftype,
                             const uint8_t *data,
                             size_t len,
                             int noack,
                             uint8_t chan)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t *req = NULL, req_len;

    req = malloc(WIFI_RPMSG_MGMT_BUF_SIZE);
    if (req) {
        memset(req, 0, WIFI_RPMSG_MGMT_BUF_SIZE);
        req[0] = 5; /* total parameter's number */
        req[1] = sizeof(uint8_t);
        req[2] = len;
        req[3] = sizeof(size_t);
        req[4] = sizeof(int);
        req[5] = sizeof(uint8_t);
        memcpy(&req[6], &iftype, req[1]);
        memcpy(&req[6] + req[1], data, req[2]);
        memcpy(&req[6] + req[1] + req[2], &len, req[3]);
        memcpy(&req[6] + req[1] + req[2] + req[3], &noack, req[4]);
        memcpy(&req[6] + req[1] + req[2] + req[3] + req[4], &chan, req[5]);
        req_len = 6 + req[1] + req[2] + req[3] + req[4] + req[5];
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SEND_MLME,
                                  req,
                                  req_len,
                                  &rsp,
                                  &rsp_len,
                                  &retu,
                                  &retu_len);

        if (ret || retu_len == -1) {
            retu = -1;
        }

        free(req);
    }

    return retu;
}

int wifi_hal_data_rate_set(const uint8_t *mac_addr, uint32_t rate_idx)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    uint8_t req[16], req_len;

    memset(req, 0, sizeof(req));
    /* total parameter's number */
    req[0] = 2;
    req[1] = sizeof(uint8_t) * ETH_ALEN;
    req[2] = sizeof(uint32_t);

    if (mac_addr != NULL)
        memcpy(&req[3], mac_addr, req[1]);

    memcpy(&req[3] + req[1], &rate_idx, req[2]);
    req_len = 3 + req[1] + req[2];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SET_FIX_RATE,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_noa_request(uint8_t iftype, struct bwifi_noa_config *config)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32] = {0}, req_len = 0;

    if (sizeof(struct bwifi_noa_config) > 255) {
        TRACE(0, "%s arg too large error", __func__);
        return -1;
    }

    /* total parameter's number */
    req[0] = 2;
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(struct bwifi_noa_config);
    req_len = 3 + req[1] + req[2];
    if (req_len > 32) {
        TRACE(0, "%s req_len too large error", __func__);
        return -1;
    }
    memcpy(&req[3], &iftype, req[1]);
    memcpy(&req[3] + req[1], config, req[2]);

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_NOA_REQUEST,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_twt_setup(const uint8_t *addr, uint8_t setup_type, struct bwifi_twt_config *config)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32] = {0}, req_len = 0;

    req[0] = 3; /* total parameter's number */
    req[1] = sizeof(uint8_t) * ETH_ALEN;
    req[2] = sizeof(uint8_t);
    req[3] = sizeof(struct bwifi_twt_config);
    memcpy(&req[4], addr, req[1]);
    memcpy(&req[4] + req[1], &setup_type, req[2]);
    memcpy(&req[4] + req[1] + req[2], config, req[3]);
    req_len = 4 + req[1] + req[2] + req[3];

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_TWT_SETUP,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_twt_teardown(const uint8_t *addr, uint8_t flow_id)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[16] = {0}, req_len = 0;

    req[0] = 2; /* total parameter's number */
    req[1] = sizeof(uint8_t) * ETH_ALEN;
    req[2] = sizeof(uint8_t);
    memcpy(&req[3], addr, req[1]);
    memcpy(&req[3] + req[1], &flow_id, req[2]);
    req_len = 3 + req[1] + req[2];

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_TWT_TEARDOWN,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_coex_cmd(struct coex_cmd_param param)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    uint8_t req[32], req_len;

    memset(req, 0, sizeof(req));
    req[0] = 2; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(uint32_t) * param.len;
    memcpy(&req[3], &param.id, req[1]);
    memcpy(&req[3] + req[1], param.value, req[2]);
    req_len = 3 + req[1] + req[2];

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_COEX_CMD,
                              req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_reset(void)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_WIFI_RESET,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_data_recv_cb_set(eth_input_handler hdl)
{
    // rpmsg_host_recv_wf_data_hook(hdl);
    eth_input_hook = hdl;
    return 0;
}

#ifdef CSI_REPORT
int wifi_hal_csi_recv_cb_set(csi_recv_handler hdl)
{
    // wifi_host_recv_csi_hook(hdl);

    return -1;
}
#endif

#ifdef __SNIFFER_MODE__
int wifi_hal_sniff_recv_cb_set(sniffer_input_handler cb1)
{
    // rpmsg_host_recv_sniffer_hook(cb1);
    sniffer_handler_hook = cb1;
    return 0;
}

/* to do: unknown param length */
int wifi_hal_sniffer_cmd(int cmd, void *param)
{
#if 0
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_SNIFFER_CMD,
                              PADDING_NULL,
                              PADDING_LEN,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
#endif

    return -1;
}
#endif

#ifndef WIFI_RPMSG_WAKEUP_V2
static void wifi_hal_host_wifi_wakeup_tx(struct rpmsg_if_buf *buf)
{
    uint32_t lock;
    uint32_t host_ref_cnt;
    uint32_t tx_used_cnt;

    lock = int_lock();
    host_ref_cnt = wifi_dev_buf->host_ref_cnt++;
    tx_used_cnt = wifi_dev_buf->tx_used_cnt;
    int_unlock(lock);

    if (host_ref_cnt == 0 && tx_used_cnt == 0)
        rpmsg_host_wifi_wakeup_tx(true);
}

static void  wifi_hal_dec_host_ref_cnt(struct rpmsg_if_buf *buf)
{
    uint32_t lock;

    lock = int_lock();
    buf->host_ref_cnt--;
    int_unlock(lock);
}
#endif

uint8_t **wifi_hal_get_send_buf(void)
{
    uint8_t **send_buf = NULL;
    struct rpmsg_buf_desc *desc = NULL;
#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
#endif
    struct rpmsg_data_header *data_hdr = NULL;
    static uint8_t idx = 0;
    uint32_t lock;

    if (wifi_dev_buf == NULL) {
        TRACE(0, "%s, rpmsg is not ready", __func__);
        return NULL;
    }

    lock = int_lock();
    desc = (struct rpmsg_buf_desc *)&wifi_dev_buf->rpmsg_if_data_buf[idx];
    if (!desc->in_use) {
        desc->in_use = 1;
        desc->buf_type = BUF_TYPE_DATA;
        desc->buf_idx = idx;
        idx = (idx + 1) % RPMSG_IF_DATA_CNT;
        int_unlock(lock);
#ifndef WIFI_RPMSG_WAKEUP_V2
        wifi_hal_host_wifi_wakeup_tx(wifi_dev_buf);
#endif
#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
        data_hdr = (struct rpmsg_data_header *)desc->buf;
        data_hdr->payload_addr = (uint32_t)desc;
        send_buf = (uint8_t **)data_hdr;
#else
        ctrl_hdr = (struct rpmsg_ctrl_header *)(&desc->buf[RPMSG_IF_DATA_SIZE - RPMSG_TOTAL_HDR_LEN]);
        data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
        rpmsg_ctrl_header_fill(ctrl_hdr, IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND, RPMSG_DATA_HEADER_LEN);
        data_hdr->payload_addr = (uint32_t)desc;
        send_buf = &(desc->buf);
#endif
    } else {
        int_unlock(lock);
    }
    return send_buf;
}

int wifi_hal_data_send(uint8_t devnum, uint8_t **tx_buf, uint16_t tx_len)
{
    struct rpmsg_ctrl_header *ctrl_hdr = NULL;
    struct rpmsg_data_header *data_hdr = NULL;

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    ASSERT(tx_buf && *tx_buf, "%s parameters are invalid", __func__);
    ctrl_hdr = (struct rpmsg_ctrl_header *)(*tx_buf + RPMSG_IF_DATA_SIZE - RPMSG_TOTAL_HDR_LEN);
    data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);
    data_hdr->msg_len = tx_len;
    data_hdr->msg_type = devnum;

    tx_len = RPMSG_TOTAL_HDR_LEN;
#else
    struct rpmsg_buf_desc *desc = NULL;

    if (tx_len == 0) { // just do notification
        desc = (struct rpmsg_buf_desc *)tx_buf;
        data_hdr = (struct rpmsg_data_header *)desc->buf;

        if (data_hdr->ctrl_type == IF_RMPSG_DATA_HDR_CTRL_TYPE_FREE_RX_BUF) { // notify rx free
            return rpmsg_host_wifi_notify_rx_done(tx_buf);
        } else { // notify tx data
            return rpmsg_host_wifi_notify_tx(tx_buf);
        }
    } else { // send rpmsg to device
        ctrl_hdr = (struct rpmsg_ctrl_header *)tx_buf;
    }
#endif

    __DMB();

#ifndef WIFI_RPMSG_WAKEUP_V2
    wifi_hal_dec_host_ref_cnt(wifi_dev_buf);
#endif

    return rpmsg_host_send_wifi_data(devnum, (uint8_t *)ctrl_hdr, tx_len);
}

#ifdef WIFI_RPMSG_WAKEUP_V2
int wifi_hal_wakeup_tx(bool wakeup)
{
    return rpmsg_host_wifi_wakeup_tx(wakeup);
}
#endif

int wifi_hal_event_cb_set(evt_recv_handler hdl)
{
    evt_recv_hook = hdl;

    return 0;
}

int wifi_hal_str_cmd(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size)
{
    int ret, retu = -1, retu_len, rsp_len = -1;
    uint8_t req[128], req_len;


    if (strstr((char *)cmd_buf, "besphy start")) {
        rf_test_flag = false;
    }

    memset(req, 0, sizeof(req));
    req[0] = 3; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = strlen((char *)cmd_buf);
    req[3] = sizeof(uint32_t);
    memcpy(&req[4], &type, req[1]);
    memcpy(&req[4] + req[1], cmd_buf, req[2]);
    memcpy(&req[4] + req[1] + req[2], &rsp_size, req[3]);
    req_len = 4 + req[1] + req[2] + req[3];
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_STR_CMD,
                              req,
                              req_len,
                              rsp_buf,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    if (strstr((char *)cmd_buf, "besphy start")) {
        /* wait device rf test mode ready */
        do {
            TRACE(0, "wait device rf test mode ok...\r\n");
            osDelay(500);
        } while (!rf_test_flag);
    }

    return retu;
}

int wifi_hal_dat_cmd(uint8_t type, uint8_t *data_buf, size_t buf_len)
{
#define MAX_LEN_ONE_TIME 240
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    int circle = buf_len / MAX_LEN_ONE_TIME, left = buf_len % MAX_LEN_ONE_TIME, i;
    uint8_t len_type[5] = {0};

    memcpy(len_type, &type, sizeof(uint8_t));
    memcpy(len_type + sizeof(uint8_t), &buf_len, sizeof(size_t));

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DAT_CMD,
                              len_type,
                              5,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);
    if (retu < 0) {
        TRACE(0, "%s, send data len_type fail: %d\n", __func__, retu);
        return retu;
    }

    if (type == DATA_CMD_RF_POWER_CFG_GET_TABLE) {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DAT_CMD,
                                  PADDING_NULL,
                                  PADDING_LEN,
                                  data_buf,
                                  &rsp_len,
                                  &retu,
                                  &retu_len);
    } else {
        for (i = 0; i < circle; i++) {
            ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DAT_CMD,
                                       data_buf + i * MAX_LEN_ONE_TIME,
                                       MAX_LEN_ONE_TIME,
                                       &rsp,
                                       &rsp_len,
                                       &retu,
                                       &retu_len);
        }
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_DAT_CMD,
                                   data_buf + circle * MAX_LEN_ONE_TIME,
                                   left,
                                   &rsp,
                                   &rsp_len,
                                   &retu,
                                   &retu_len);
    }


    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

#ifdef ENABLE_FW_KEEP_ALIVE
int wifi_hal_set_ip_alive(struct ip_alive_param *paras)
{
    uint8_t tx_buf[128] = {0};
    uint8_t *pbuf = tx_buf;
    uint8_t key_len = 16, iv_len = 16, total_len = 0;
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;
    /*the paras_head_bytes equal bytes of struct ip_alive_param first 9 members*/
    uint8_t paras_head_bytes = 18;

    if (paras == NULL) {
        return -1;
    }
    memcpy(pbuf, paras, paras_head_bytes);
    pbuf += paras_head_bytes;

    if (paras->payload_len == 0) {
        *pbuf = 0;
        *pbuf++ = 0;
        *pbuf++ = 0;
    } else if ((paras->payload_len > 0) && (paras->payload != NULL)) {
        memcpy(pbuf, paras->payload, paras->payload_len);
        pbuf += paras->payload_len;

        if (paras->proto == 1) { //tcp
            memcpy(pbuf, paras->key, key_len);
            pbuf += key_len;
            memcpy(pbuf, paras->iv, iv_len);
            pbuf += iv_len;
        } else { //udp
            *pbuf++ = 0;
            *pbuf++ = 0;
        }
    }
    total_len = pbuf - tx_buf;
    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_IP_ALIVE,
                              tx_buf,
                              total_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }
    return retu;
}
#endif

#ifdef __P2P_MODE_SUPPORT__
int wifi_hal_p2p_cmd(uint8_t *cmd_buf, uint8_t cmd_len, char *rsp_buf, int *rsp_size)
{
    int ret, retu = -1, retu_len, rsp_len = -1;
    uint8_t req[256], req_len = 0;

    if (cmd_len > 128) {
        return -1;
    }

    memset(req, 0, sizeof(req));
    req[0] = 2; /* total parameter's number */
    req[1] = cmd_len;
    req[2] = sizeof(int);
    memcpy(&req[3], cmd_buf, req[1]);
    if (rsp_size)
        memcpy(&req[3] + req[1], rsp_size, req[2]);
    req_len = 3 + req[1] + req[2];

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_P2P_CMD,
                               req,
                               req_len,
                               rsp_buf,
                               &rsp_len,
                               &retu,
                               &retu_len);

    if (ret || retu_len == -1) {
        if (rsp_size) {
            *rsp_size = 0;
        }
        retu = -1;
    }
    if (rsp_size) {
        *rsp_size = rsp_len;
    }

    TRACE(0, "%s: ret=%d retu=%d retu_len=%d", __func__, ret, retu, retu_len);

    return retu;
}

int wifi_hal_p2p_persistent_connect(struct bwifi_p2p_connect_config *p2p_config)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_P2P_PERSISTENT_CONNECT,
                               p2p_config,
                               sizeof(struct bwifi_p2p_connect_config),
                               &rsp,
                               &rsp_len,
                               &retu,
                               &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    TRACE(0, "%s: ret=%d retu=%d retu_len=%d", __func__, ret, retu, retu_len);

    return retu;
}
#endif

int wifi_hal_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr)
{
    int ret, retu = -1, retu_len, req_len, rsp, rsp_len = -1;

    req_len = sizeof(*hdr) + hdr->cmd_len;

    if (hdr->cmd_id & VENDOR_CMD_GET_INFO) {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_EXT_VENDOR_CMD,
                                   hdr,
                                   req_len,
                                   hdr + 1,
                                   &rsp_len,
                                   &retu);
    } else {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_EXT_VENDOR_CMD,
                                   hdr,
                                   req_len,
                                   &rsp,
                                   &rsp_len,
                                   &retu);
    }

    if (ret) {
        retu = -1;
    }

    return retu;
}

#ifdef __RXF_HELPER__
int wifi_hal_rxf_enable(uint8_t en)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_RXF_ENABLE,
                               &en,
                               sizeof(uint8_t),
                               &rsp,
                               &rsp_len,
                               &retu,
                               &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_rxf_update(uint8_t *buf, uint16_t len)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    if (buf && len) {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_RXF_UPDATE,
                                   buf,
                                   len,
                                   &rsp,
                                   &rsp_len,
                                   &retu,
                                   &retu_len);
    } else {
        ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_RXF_UPDATE,
                                   PADDING_NULL,
                                   PADDING_LEN,
                                   &rsp,
                                   &rsp_len,
                                   &retu,
                                   &retu_len);
    }

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

#ifdef __SET_MULTICAST_FILTER__
int wifi_hal_set_multicast_filter(struct multicast_filter_param *paras)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_MULTICAST_FILTER,
                              paras,
                              sizeof(struct multicast_filter_param),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

#ifdef __SET_BROADCAST_FILTER__
int wifi_hal_set_broadcast_filter(uint8_t enable)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_BROADCAST_FILTER,
                              &enable,
                              sizeof(uint8_t),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

#ifdef __SET_ARP_OFFLOAD__
int wifi_hal_set_arp_offload(uint32_t ipv4_addr)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_ARP_OFFLOAD,
                              &ipv4_addr,
                              sizeof(uint32_t),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
int wifi_hal_set_arp_keepalive(uint8_t iftype, uint8_t enable)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    uint8_t req[16] = {0}, req_len = 0;

    req[0] = 2; /* total parameter's number */
    req[1] = sizeof(uint8_t);
    req[2] = sizeof(uint8_t);
    memcpy(&req[3], &iftype, req[1]);
    memcpy(&req[3] + req[1], &enable, req[2]);
    req_len = 3 + req[1] + req[2];

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_ARP_KEEPALIVE,
                              &req,
                              req_len,
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

#ifdef __SET_BEACON_FILTER__
int wifi_hal_set_beacon_filter(uint8_t enable)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_BEACON_FILTER,
                              &enable,
                              sizeof(uint8_t),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}
#endif

int wifi_hal_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats)
{
    int ret, retu = -1, retu_len, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_TP_DGB_STATS,
                              PADDING_NULL,
                              PADDING_LEN,
                              stats,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_get_lp_dbg_info(struct bwifi_lp_dbg_info *info)
{
    int ret, retu = -1, retu_len, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_GET_LP_DBG_INFO,
                              PADDING_NULL,
                              PADDING_LEN,
                              info,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

int wifi_hal_enable_rate_stats(bool enable)
{
    int ret, retu = -1, retu_len, rsp, rsp_len = -1;

    ret = wifi_send_rpmsg_mgmt(IF_RMPSG_MGMT_RATE_STATS_EN,
                              &enable,
                              sizeof(bool),
                              &rsp,
                              &rsp_len,
                              &retu,
                              &retu_len);

    if (ret || retu_len == -1) {
        retu = -1;
    }

    return retu;
}

struct bwifi_hal_ops whops = {
    .add_network = wifi_hal_add_network,
    .modify_network = wifi_hal_modify_network,
    .count_networks = wifi_hal_count_networks,
    .get_networks = wifi_hal_get_networks,
    .del_network = wifi_hal_del_network,
    .enable_network = wifi_hal_enable_network,
    .disable_network = wifi_hal_disable_network,
    .start_scan = wifi_hal_scan,
    .config_scan = wifi_hal_config_scan,
    .get_scan_result = wifi_hal_get_scan_result,
    .flush_scan_result = wifi_hal_flush_scan_result,
    .start_connect = wifi_hal_connect,
    .wps_bss_find = wifi_hal_wps_bss_find,
    .wps_connect = wifi_hal_wps_connect,
    .disconnect = wifi_hal_disconnect,
    .get_current_ssid = wifi_hal_get_current_ssid,
    .get_current_bssid = wifi_hal_get_current_bssid,
    .get_dev_mac = wifi_hal_get_dev_mac,
    .get_current_rate = wifi_hal_get_current_rate,
    .get_station_linkinfo = wifi_hal_get_station_linkinfo,
    .get_current_rssi = wifi_hal_get_current_rssi,
    .set_ifa_ip = wifi_hal_set_ifa_ip,
    .work_channel_notify = wifi_hal_work_channel_notify,
    .traffic_stat_en = wifi_hal_traffic_stat_en,
    .traffic_stat_get = wifi_hal_traffic_stat_get,
    .init = wifi_hal_init,
    .deinit = wifi_hal_deinit,
    .ps_mode_set = wifi_hal_ps_mode_set,
#ifdef __AP_MODE__
    .softap_start = wifi_hal_softap_start,
    .softap_stop = wifi_hal_softap_stop,
    .softap_config_set = wifi_hal_softap_config_set,
    .softap_peer_num_set = wifi_hal_softap_peer_num_set,
    .softap_vendor_elements_set = wifi_hal_softap_vendor_elements_set,
    .softap_peer_query = wifi_hal_softap_peer_query,
    .softap_disconnect_sta = wifi_hal_softap_disconnect_sta,
#endif
    .channel_switch = wifi_hal_channel_switch,
    .set_country_code = wifi_hal_set_country_code,
    .get_country_code = wifi_hal_get_country_code,
    .set_wpa_log_level = wifi_hal_set_wpa_log_level,
    .set_probe_req_filter = wifi_hal_set_probe_req_filter,
    .send_mgmt_frame = wifi_hal_send_mgmt_frame,
    .data_rate_set = wifi_hal_data_rate_set,
    .noa_request = wifi_hal_noa_request,
    .twt_setup = wifi_hal_twt_setup,
    .twt_teardown = wifi_hal_twt_teardown,
    .coex_cmd = wifi_hal_coex_cmd,
    .reset = wifi_hal_reset,
    .data_recv_cb_set = wifi_hal_data_recv_cb_set,
#ifdef CSI_REPORT
    .csi_recv_cb_set = wifi_hal_csi_recv_cb_set,
#endif
    .get_send_buf = wifi_hal_get_send_buf,
    .data_send = wifi_hal_data_send,
#ifdef WIFI_RPMSG_WAKEUP_V2
    .wakeup_tx = wifi_hal_wakeup_tx,
#endif
    .event_cb_set = wifi_hal_event_cb_set,
    .str_cmd = wifi_hal_str_cmd,
    .dat_cmd = wifi_hal_dat_cmd,
#ifdef __SNIFFER_MODE__
    .sniffer_recv_cb_set = wifi_hal_sniff_recv_cb_set,
    .sniffer_cmd = wifi_hal_sniffer_cmd,
#endif
#ifdef ENABLE_FW_KEEP_ALIVE
    .set_ip_alive = wifi_hal_set_ip_alive,
#endif
#ifdef __P2P_MODE_SUPPORT__
    .p2p_cmd = wifi_hal_p2p_cmd,
    .p2p_persistent_connect = wifi_hal_p2p_persistent_connect,
#endif
    .ext_vendor_cmd = wifi_hal_ext_vendor_cmd,
#ifdef __RXF_HELPER__
    .rxf_enable = wifi_hal_rxf_enable,
    .rxf_update = wifi_hal_rxf_update,
#endif
#ifdef __SET_MULTICAST_FILTER__
    .set_multicast_filter = wifi_hal_set_multicast_filter,
#endif
#ifdef __SET_BROADCAST_FILTER__
    .set_broadcast_filter = wifi_hal_set_broadcast_filter,
#endif
#ifdef __SET_ARP_OFFLOAD__
    .set_arp_offload = wifi_hal_set_arp_offload,
#endif
#ifdef __SET_ARP_KEEP_ALIVE__
    .set_arp_keepalive = wifi_hal_set_arp_keepalive,
#endif
#ifdef __SET_BEACON_FILTER__
    .set_beacon_filter = wifi_hal_set_beacon_filter,
#endif
    .get_tp_dbg_stats = wifi_hal_get_tp_dbg_stats,
    .get_lp_dbg_info = wifi_hal_get_lp_dbg_info,
    .rate_stats_en = wifi_hal_enable_rate_stats,
};
