/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "hal_iomux.h"
#include "hal_trace.h"
#include "stdlib.h"
#include "string.h"
#include "stdio.h"
#include "reg_sdio_device.h"
#include "hal_sdio_device.h"
#include "cmsis_os2.h"
#include "list.h"
#include "bwifi_interface.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv.h"
#include "norflash_api.h"
#include "factory_section.h"
#include "hal_bootmode.h"
#include "net_memory.h"
#include "net_system.h"
#include "lwiphooks.h"
#include "hal_sleep.h"
#include "rtos_sdio_msg.h"
#include "sdio_device_adapter.h"
#include "net_misc.h"

#if 1
#define SDIO_DEVICE_TRACE(n, s, ...)    TRACE(n, "[%u]" s, TICKS_TO_MS(hal_sys_timer_get()), ##__VA_ARGS__)
#else
#define SDIO_DEVICE_TRACE(n, s, ...)    TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

#define PADDING_NULL            ("NULL")
#define PADDING_LEN             (strlen(PADDING_NULL))

#define IF_SEND_TMO             (5*1000)
#define SDIO_IF_DATA_SIZE       (1600)

/* The last SDIO_LOCAL_RETU_LEN bytes is assumed to hold the
 * return value of the remote function's.
 */
#define SDIO_LOCAL_RETU_LEN     (4)
#define SDIO_LOCAL_RESP_LEN     (4)
#define MAX_RSP_BUF_LEN         (4096+1024)

#define FREE_NTS_HEAP_LIMIT     (24*1024)

static void sdio_header_fill(enum IF_SDIO_MSG_TYPE type, uint16_t len,
                             struct sdio_data_header *header)
{
    if (!header) {
        SDIO_DEVICE_TRACE(0, "%s, invalid param!", __func__);
        return;
    }
    header->msg_len = len;
    header->msg_type = type;
}

static void sdio_device_get_txbuf(void **buf_src, uint8_t **buf, uint32_t size)
{
    uint8_t **tx_buf = NULL;
    *buf_src = NULL;
    *buf = NULL;
    static int loop = 0;
    int count = 0;

    /* check free nts heap size; */
    uint32_t free_heap = nts_get_free_heap_size();
    if (free_heap < FREE_NTS_HEAP_LIMIT) {
        SDIO_DEVICE_TRACE(0, "free_heap < FREE_NTS_HEAP_LIMIT!!!");
        return;
    }

    tx_buf = (uint8_t **)BWIFI_HAL_API_CALL(get_send_buf);
    while(tx_buf == NULL) {
        loop++;
        tx_buf = (uint8_t **)BWIFI_HAL_API_CALL(get_send_buf);
        if ((loop % 10) == 0) {
            count++;
            SDIO_DEVICE_TRACE(0, "%s loop=%d cnt=%d\n", __func__, loop, count);
        }
    }
    loop = 0;
    *buf_src = tx_buf;
    *buf = *tx_buf;
    // SDIO_DEVICE_TRACE(0, "%s, *buf_src:%p, *buf:%p", __func__, (uint8_t *)buf_src, (uint8_t *)buf);
}

static int sdio_device_evt_input(BWIFI_SYSTEM_EVENT_T *event)
{
    int len, ret;
    uint8_t *event_info = NULL;

    if (event->event_id == EVENT_STAMODE_DISCONNECTED ||
        event->event_id == EVENT_STAMODE_CONNECTED) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        SDIO_DEVICE_TRACE(0, "evt:%d, sys freq calc: %d\n", event->event_id, net_sysfreq_get());
    }

    len = sizeof(BWIFI_SYSTEM_EVENT_T);
    event_info = malloc(len + SDIO_DATA_HEADER_LEN);
    if (!event_info) {
        SDIO_DEVICE_TRACE(0, "%s, event_info malloc failed!", __func__);
        return -1;
    }

    memcpy(event_info + SDIO_DATA_HEADER_LEN, event, len);

    sdio_header_fill(IF_SDIO_MGMT_EVENT_UPLOAD, len, (struct sdio_data_header *)event_info);

    ret = sdio_send_to_peer(IF_SDIO_MGMT_EVENT_UPLOAD, event_info, len + SDIO_DATA_HEADER_LEN, IF_SEND_TMO);
    if(ret) {
        SDIO_DEVICE_TRACE(0, "send evt to sdio host failed!");
    }

    if (event_info)
        free(event_info);

    return ret;
}

err_t sdio_device_eth_input(uint8_t devnum, void *buf, int size)
{
    int ret;

    //SDIO_DEVICE_TRACE(0, "%s %d devnum:%d, buf:%p, len:%d", __func__, __LINE__, devnum, buf, size);
    //SDIO_DEVICE_TRACE(0, "align_buf:%p, tx_len:%d", align_buf, tx_len);

    buf = (void *)((uint32_t)buf - SDIO_DATA_HEADER_LEN);
    sdio_header_fill(devnum, size, (struct sdio_data_header *)buf);
    size += SDIO_DATA_HEADER_LEN;

    ret = sdio_send_to_peer(devnum, (uint8_t *)buf, size, IF_SEND_TMO);
    if (ret)
        SDIO_DEVICE_TRACE(0, "send data to sdio host failed!");

    return ret;
}

#ifdef __SNIFFER_ESHELL__
int sdio_device_sniffer_input(const u8 *data, u16 data_len, int signal)
{
    enum IF_SDIO_MSG_TYPE msg;
    u8 *real_data = NULL;
    int ret;

    real_data = (u8 *)malloc(data_len + 10);

#error "please fix the sdio adapter driver"
    memcpy(real_data, data, data_len);
    sprintf(real_data + data_len, "%d", signal);
    msg = IF_SDIO_MGMT_SNIFFER;
    //SDIO_DEVICE_TRACE(0, "input %d signal %d",data_len, signal);
    ret = sdio_send_to_peer(msg, real_data, data_len + 10);
    if (ret)
        SDIO_DEVICE_TRACE(0, "!!!!!!send data to sdio host failed!!!!!");

    return 0;
}
#endif

void wifi_device_sdio_recv_handler(uint8_t msg, void *buf_src, int len)
{
    int ret = 0;

    //SDIO_DEVICE_TRACE(0, "%s %d msg=%d, len=%d, buf_src:%p", __func__, __LINE__, msg, len, (uint8_t *)buf_src);
    //SDIO_DEVICE_TRACE(0, "%x %x %x %x", buf[0], buf[1], buf[2], buf[3]);

    if (msg >= IF_SDIO_DEV_STATION && msg <= IF_SDIO_DEV_P2P) {
        int devnum = msg;
        uint8_t **tx_buf = NULL;
        tx_buf = (uint8_t **)buf_src;
        if(tx_buf != NULL)
            ret = BWIFI_HAL_API_CALL(data_send, devnum, tx_buf, len + 4);
        else
            SDIO_DEVICE_TRACE(0, "tx_buf == NULL!!!");
    } else if (msg > IF_SDIO_MGMT_FIRST && msg < IF_SDIO_MGMT_EVENT_UPLOAD) {
        uint8_t *buf = (uint8_t *)buf_src;
        //uint8_t need_reboot = 0;
        uint8_t *response = NULL;
        int rsp_len = SDIO_LOCAL_RESP_LEN, hd_len, tx_len;

        buf = buf + SDIO_DATA_HEADER_LEN;

        hd_len = (SDIO_LOCAL_RESP_LEN + SDIO_LOCAL_RETU_LEN);
        response = malloc(MAX_RSP_BUF_LEN + SDIO_DATA_HEADER_LEN);
        ASSERT(response, "alloc response failed");
        memset(response, 0, MAX_RSP_BUF_LEN + SDIO_DATA_HEADER_LEN);
        response = response + SDIO_DATA_HEADER_LEN;
        switch (msg) {
            case IF_SDIO_MGMT_ADD_NETWORK: {
                struct bwifi_network_config *config;

                config = (struct bwifi_network_config *)buf;
                config->hidden = 1;
                config->mfp = 1;
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
                ret = BWIFI_HAL_API_CALL(add_network, config);
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_MODIFY_NETWORK: {
                struct bwifi_config_item *item;

                item = (struct bwifi_config_item *)buf;
                ret = BWIFI_HAL_API_CALL(modify_network, item);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_CNT_NETWORK: {
                ret = BWIFI_HAL_API_CALL(count_networks);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_GET_NETWORK: {
                int count;
                struct bwifi_network_info *network;

                memcpy(&count, buf, sizeof(int));
                rsp_len = sizeof(struct bwifi_network_info) * count;
                network = (struct bwifi_network_info *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_networks, network, count);
            }
            break;

            case IF_SDIO_MGMT_DEL_NETWORK: {
                struct bwifi_network_config *config;

                if (len == PADDING_LEN &&
                    strncmp((char *)buf, PADDING_NULL, len) == 0) {
                    config = NULL;
                } else {
                    config = (struct bwifi_network_config *)buf;
                }
                ret = BWIFI_HAL_API_CALL(del_network, config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_EN_NETWORK: {
                int nid;

                memcpy(&nid, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(enable_network, nid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_DIS_NETWORK: {
                int nid;

                memcpy(&nid, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(disable_network, nid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_SCAN: {
                ret = BWIFI_HAL_API_CALL(start_scan);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_CFG_SCAN: {
                struct cfg_scan {
                    uint8_t ssid[32];
                    uint8_t ssid_len;
                    uint8_t channels[32];
                    uint8_t band;
                    uint8_t passive;
                    uint8_t max_probes;
                    uint32_t probe_interval_ms;
                    uint32_t duration_ms;
                } cfg_scan cfg_scan;
                struct bwifi_ssid ssid;
                struct bwifi_scan_config scan_config;

                cfg_scan = *((struct cfg_scan *)buf);
                /* Only support scan one ssid at the same time. */
                ssid.ssid_len = cfg_scan.ssid_len;
                if (cfg_scan.ssid_len) {
                    memcpy(ssid.ssid, cfg_scan.ssid, cfg_scan.ssid_len);
                    ssid.next = NULL;
                    scan_config.ssid = &ssid;
                } else {
                    scan_config.ssid = NULL;
                }

                if (cfg_scan.channels[0]) {
                    scan_config.channels = cfg_scan.channels;
                } else {
                    scan_config.channels = NULL;
                }

                scan_config.band = cfg_scan.band;
                scan_config.passive = cfg_scan.passive;
                scan_config.max_probes = cfg_scan.max_probes;
                scan_config.duration_ms = cfg_scan.duration_ms;

                ret = BWIFI_HAL_API_CALL(config_scan, &scan_config);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_ABORT_SCAN: {
                ret = BWIFI_HAL_API_CALL(abort_scan);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_GET_SCAN_RES: {
                int count;
                struct bwifi_bss_info *result;

                memcpy(&count, buf, sizeof(int));
                rsp_len = sizeof(struct bwifi_bss_info) * count;
                result = (struct bwifi_bss_info *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_scan_result, result, count);
            }
            break;

            case IF_SDIO_MGMT_FLUSH_SCAN_RES: {
                ret = BWIFI_HAL_API_CALL(flush_scan_result);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_CONN: {
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
                SDIO_DEVICE_TRACE(0, "connect, sys freq calc: %d\n", net_sysfreq_get());

                ret = BWIFI_HAL_API_CALL(start_connect);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_WPS_WILD_OK: {
                struct bwifi_bss_info *bss;

                bss = (struct bwifi_bss_info *)buf;
                ret = BWIFI_HAL_API_CALL(wps_bss_find, bss);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_WPS_PBC: {
                uint8_t *bssid;

                bssid = (uint8_t *)buf;
                ret = BWIFI_HAL_API_CALL(wps_connect, bssid);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_DISC: {
                ret = BWIFI_HAL_API_CALL(disconnect);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_GET_SSID: {
                struct bwifi_ssid *ssid_param;

                ssid_param = (struct bwifi_ssid *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_current_ssid, ssid_param->ssid, &ssid_param->ssid_len);
                rsp_len = sizeof(struct bwifi_ssid);
            }
            break;

            case IF_SDIO_MGMT_GET_BSSID: {
                uint8_t *bssid;

                bssid = (uint8_t *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_current_bssid, bssid);
                rsp_len = 6;
            }
            break;

            case IF_SDIO_MGMT_GET_MAC: {
                uint8_t iftype, *addr;

                memcpy(&iftype, buf, sizeof(uint8_t));
                addr = (uint8_t *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_dev_mac, iftype, addr);
                rsp_len = 6;
            }
            break;

            case IF_SDIO_MGMT_GET_CURR_RATE: {
                ret = BWIFI_HAL_API_CALL(get_current_rate);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_GET_LINKINFO: {
                bwifi_station_linkinfo *info;
                uint8_t addr[ETH_ALEN];
                uint8_t addr_null[ETH_ALEN] = {0};

                memcpy(addr, buf, ETH_ALEN);
                info = (bwifi_station_linkinfo *)(response + hd_len);
                if (!memcmp(addr, addr_null, ETH_ALEN))
                    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, NULL, info);
                else
                    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, addr, info);
                rsp_len = sizeof(bwifi_station_linkinfo);
            }
            break;

            case IF_SDIO_MGMT_GET_RSSI: {
                ret = BWIFI_HAL_API_CALL(get_current_rssi);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_IFA_ADDR: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint32_t ip[3];

                memcpy(&iftype, &req[3], req[1]);
                memcpy(ip, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(set_ifa_ip, iftype, ip);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_WORK_CHANNEL: {
                uint8_t ch;

                memcpy(&ch, buf, sizeof(uint8_t));
                ret = BWIFI_HAL_API_CALL(work_channel_notify, ch);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_STAT_EN: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t en;
                uint8_t interval_sec;

                memcpy(&en, &req[3], req[1]);
                memcpy(&interval_sec, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(traffic_stat_en, en, interval_sec);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_STAT_GET: {
                uint8_t clear;
                bwifi_trans_stat *stat = (bwifi_trans_stat *)(response + hd_len);

                memcpy(&clear, buf, sizeof(uint8_t));
                ret = BWIFI_HAL_API_CALL(traffic_stat_get, stat, clear);
                rsp_len = sizeof(bwifi_trans_stat);
            }
            break;

            case IF_SDIO_MGMT_NET_INIT: {
                uint8_t flag;

                BWIFI_HAL_API_CALL(event_cb_set, sdio_device_evt_input);
                BWIFI_HAL_API_CALL(data_recv_cb_set, (eth_input_handler)sdio_device_eth_input);
                memcpy(&flag, buf, sizeof(uint8_t));
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, NET_HIGHEST_FREQ);
                SDIO_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
                ret = BWIFI_HAL_API_CALL(init, flag);
                net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, HAL_CMU_FREQ_32K);
                SDIO_DEVICE_TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

                sdio_device_data_buf_get_reg(sdio_device_get_txbuf);
                sdio_data_buff_init();

                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_NET_DEINIT: {
                ret = BWIFI_HAL_API_CALL(deinit, 0);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_PS: {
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
            case IF_SDIO_MGMT_AP_UP: {
                ret = BWIFI_HAL_API_CALL(softap_start);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_AP_DOWN: {
                ret = BWIFI_HAL_API_CALL(softap_stop);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_AP_CFG: {
                struct bwifi_ap_info *info;

                info = (struct bwifi_ap_info *)buf;
                ret = BWIFI_HAL_API_CALL(softap_config_set, info);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_AP_SET_STA_NUM: {
                int num;

                memcpy(&num, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(softap_peer_num_set, num);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_AP_ADD_VENDOR_IE: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t ie[128];
                size_t ie_len;

                memcpy(ie, &req[3], req[1]);
                memcpy(&ie_len, &req[3] + req[1], req[2]);
                ret = BWIFI_HAL_API_CALL(softap_vendor_elements_set, ie, ie_len);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_AP_GET_STA_INFO: {
                struct bwifi_mac_addr *mac_list;
                int count;

                mac_list = (struct bwifi_mac_addr *)(response + hd_len);
                memcpy(&count, buf, sizeof(int));
                ret = BWIFI_HAL_API_CALL(softap_peer_query, mac_list, count);
                rsp_len = sizeof(struct bwifi_mac_addr) * count;
            }
            break;

            case IF_SDIO_MGMT_AP_DISCONN_STA: {
                uint8_t *mac = (uint8_t *)buf;

                ret = BWIFI_HAL_API_CALL(softap_disconnect_sta, mac);
                rsp_len = sizeof(int);
            }
            break;
#endif
            case IF_SDIO_MGMT_SW_CH: {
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

            case IF_SDIO_MGMT_SET_COUNTRY: {
                char *country;

                country = (char *)buf;
                ret = BWIFI_HAL_API_CALL(set_country_code, country);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_GET_COUNTRY: {
                char *country;

                country = (char *)(response + hd_len);
                ret = BWIFI_HAL_API_CALL(get_country_code, country);
                rsp_len = strlen(country);
            }
            break;

            case IF_SDIO_MGMT_WPA_LOG: {
                char *level = (char *)buf;

                ret = BWIFI_HAL_API_CALL(set_wpa_log_level, level);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_PROBE_REQ_FILTER: {
                uint8_t enable = *(uint8_t *)buf;

                ret = BWIFI_HAL_API_CALL(set_probe_req_filter, enable);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_SEND_MLME: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t iftype;
                uint8_t *data;
                size_t mlme_len;
                int noack;
                uint8_t chan;

                memcpy(&iftype, &req[6], req[1]);
                //memcpy(data, &req[6] + req[1], req[2]);
                data = &req[6] + req[1];
                memcpy(&mlme_len, &req[6] + req[1] + req[2], req[3]);
                memcpy(&noack, &req[6] + req[1] + req[2] + req[3], req[4]);
                memcpy(&chan, &req[6] + req[1] + req[2] + req[3] + req[4], req[5]);
                ret = BWIFI_HAL_API_CALL(send_mgmt_frame,
                                         iftype,
                                         data,
                                         mlme_len,
                                         noack,
                                         chan);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_SET_FIX_RATE: {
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

            case IF_SDIO_MGMT_TWT_SETUP: {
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

            case IF_SDIO_MGMT_TWT_TEARDOWN: {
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

            case IF_SDIO_MGMT_COEX_CMD: {
                uint8_t *req = (uint8_t *)buf;
                struct coex_cmd_param param = {0};

                memcpy(&param.id, &req[3], req[1]);
                param.value = malloc(req[2]);
                if (param.value == NULL) {
                    SDIO_DEVICE_TRACE(0,"%s IF_SDIO_MGMT_COEX_CMD malloc failed\n", __func__);
                    ret = -1;
                    rsp_len = sizeof(int);
                    break;
                }
                memcpy(param.value, &req[3] + req[1] ,req[2]);
                param.len = req[2] / sizeof(uint32_t);

                ret = BWIFI_HAL_API_CALL(coex_cmd, param);
                rsp_len = sizeof(int);

                if (param.value)
                    free(param.value);
            }
            break;

            case IF_SDIO_MGMT_WIFI_RESET: {
                ret = BWIFI_HAL_API_CALL(reset);
                rsp_len = sizeof(int);
            }
            break;

            case IF_SDIO_MGMT_STR_CMD: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t type;
                uint8_t cmd_buf[128];
                uint8_t *rsp_buf;
                size_t rsp_size;

                memset(cmd_buf, 0, sizeof(cmd_buf));
                memcpy(&type, &req[4], req[1]);
                memcpy(cmd_buf, &req[4] + req[1], req[2]);
                memcpy(&rsp_size, &req[4] + req[1] + req[2], req[3]);
                rsp_buf = response + hd_len;
                if (strstr((char *)cmd_buf, "start")) {
                    //need_reboot = 1;
                    ret = 0;
                    rsp_len = sizeof(int);
                } else {
                    ret = BWIFI_HAL_API_CALL(str_cmd, type, (char *)cmd_buf, (char *)rsp_buf, rsp_size);
                    rsp_len = strlen((const char *)rsp_buf);
                }
            }
            break;

            case IF_SDIO_MGMT_DAT_CMD: {
                static size_t total_len = 0, recv_len = 0;
                static uint8_t *recv_buf = NULL;
                uint8_t type = 0;

                ret = 0;
                rsp_len = sizeof(int);
                if (total_len) {
                    ASSERT((recv_len + len) <= total_len, "%s, recv_len too large!", __func__);
                    memcpy(recv_buf + recv_len, buf, len);
                    recv_len += len;
                    if (recv_len >= total_len) {
                        ret = BWIFI_HAL_API_CALL(dat_cmd, type, recv_buf, total_len);
                        total_len = 0;
                        recv_len = 0;
                        nts_free(recv_buf);
                        recv_buf = NULL;
                    }
                } else {
                    type = buf[0];
                    memcpy(&total_len, &buf[1], sizeof(size_t));
                    recv_buf = nts_malloc(total_len);
                    if (recv_buf == NULL) {
                        SDIO_DEVICE_TRACE(0,"%s, recv_buf malloc fail:%d\n", __func__, total_len);
                        ret = -1;
                        rsp_len = sizeof(int);
                        total_len = 0;
                        recv_len = 0;
                        break;
                    }
                }
            }
            break;

#ifdef __P2P_MODE_SUPPORT__
            case IF_SDIO_P2P_CMD: {
                uint8_t *req = (uint8_t *)buf;
                uint8_t cmd_buf[128];
                uint8_t *rsp_buf;
                size_t rsp_size;

                memset(cmd_buf, 0, sizeof(cmd_buf));
                memcpy(cmd_buf, &req[3], req[1]);
                memcpy(&rsp_size, &req[3] + req[1], req[2]);

                rsp_buf = response + hd_len;

                ret = BWIFI_HAL_API_CALL(p2p_cmd, cmd_buf, strlen((char *)cmd_buf),
                                         (char *)rsp_buf, (int *)&rsp_size);

                rsp_len = strlen((char *)rsp_buf);
            }
            break;

            case IF_SDIO_P2P_PERSISTENT_CONNECT: {
                struct bwifi_p2p_connect_config p_config = {0};
                memcpy(&p_config, (struct bwifi_p2p_connect_config *)buf,
                       sizeof(struct bwifi_p2p_connect_config));

                ret = BWIFI_HAL_API_CALL(p2p_persistent_connect, &p_config);

                rsp_len = sizeof(int);
            }
            break;
#endif

            case IF_SDIO_MGMT_EXT_VENDOR_CMD: {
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

#ifdef __SET_MULTICAST_FILTER__
            case IF_SDIO_MGMT_MULTICAST_FILTER: {
                struct multicast_filter_param *param = (struct multicast_filter_param *)buf;

                ret = BWIFI_HAL_API_CALL(set_multicast_filter, param);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_BROADCAST_FILTER__
            case IF_SDIO_MGMT_BROADCAST_FILTER: {
                uint8_t enable = *((uint8_t *)buf);

                ret = BWIFI_HAL_API_CALL(set_broadcast_filter, enable);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_ARP_OFFLOAD__
            case IF_SDIO_MGMT_ARP_OFFLOAD: {
                uint32_t addr = *((uint32_t *)buf);

                ret = BWIFI_HAL_API_CALL(set_arp_offload, addr);
                rsp_len = sizeof(int);
            }
            break;
#endif

#ifdef __SET_BEACON_FILTER__
            case IF_SDIO_MGMT_BEACON_FILTER: {
                uint8_t enable = *((uint8_t *)buf);

                ret = BWIFI_HAL_API_CALL(set_beacon_filter, enable);
                rsp_len = sizeof(int);
            }
            break;
#endif

            default:
            break;
        }

        /* padding length */
        memcpy(response, &rsp_len, SDIO_LOCAL_RESP_LEN);
        memcpy(response + SDIO_LOCAL_RESP_LEN, &ret, SDIO_LOCAL_RETU_LEN);

        response = response - SDIO_DATA_HEADER_LEN;
        tx_len = hd_len + rsp_len;

        sdio_header_fill(msg, tx_len, (struct sdio_data_header *)response);

        /* Acknowledge the mgmt message to sdio host; */
        ret = sdio_send_to_peer(msg, response, tx_len + SDIO_DATA_HEADER_LEN, IF_SEND_TMO);
        if(ret) {
            SDIO_DEVICE_TRACE(0, "send msg %d to sdio host failed!", msg);
        }
        /* release response buffer */
        free(response);

#if 0
        if (need_reboot) {
            /* TODO */
            extern int wifi_rf_start();
            char *msg = "Restarting...";
            char replay[30] = {0};

            sdio_header_fill(IF_SDIO_MGMT_DEV_REBOOT, strlen(msg), (struct sdio_data_header *)replay);
            snprintf((replay + SDIO_DATA_HEADER_LEN), sizeof(replay) - SDIO_DATA_HEADER_LEN, msg);

            sdio_send_to_peer(IF_SDIO_MGMT_DEV_REBOOT, (uint8_t *)replay, strlen(msg) + SDIO_DATA_HEADER_LEN, IF_SEND_TMO);
            wifi_rf_start();
        }
#endif
    } else {
        SDIO_DEVICE_TRACE(0, "wrong msg(%d) from host!!!", msg);
    }
}
