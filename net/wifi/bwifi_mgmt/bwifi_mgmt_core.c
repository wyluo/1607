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

#include <stdlib.h>
#include "bwifi_interface_v2_i.h"
#include "bwifi_mgmt_i.h"
#include "bwifi_mgmt.h"
#include "net_debug.h"
#include "net_system.h"
#ifdef WIFI_ADD_EXT_VENDOR_IE
#include "wifi_ext.h"
#endif

#ifdef __STA_AUX_SUPPORT__
static int bwifi_mgmt_sta_aux_open(struct bwifi_req *req);
static int bwifi_mgmt_sta_aux_close(struct bwifi_req *req);
#endif
#ifdef __AP_MODE__
static void _bwifi_mgmt_softap_stop(void);
#endif

static const char *status2str[BWIFI_STATUS_END_DEF] = {
    "IDLE",
    "DISCONNECTING",
    "SCANNING",
    "CONNECTING",
    "WPS_CONNECTING",
    "CONNECTED",
    "DHCPING",
    "GOT_IP",
    "ONLINE_SCANNING"
};
#define PRINT_STATE_INFO(intf, status) \
        TRACE(0, "%s %serror state:%s\n", __func__, BWIFI_STA_STR(intf), status2str[status])

static const char *interstate2str[INTER_STATE_END_DEF] = {
    "INVALID",
    "SCANNING",
    "AUTHENTICATING",
    "AUTH_REJECT",
    "AUTH_TIMEOUT",
    "ASSOCIATING",
    "ASSOC_REJECT",
    "ASSOC_TIMEOUT",
    "ASSOCIATED",
    "4WAY_HANDSHAKE",
    "HANDSHAKE_FAIL",
    "GROUP_HANDSHAKE"
};

/*******************************************************************************
 * Common API
 ******************************************************************************/

static void _bwifi_mgmt_change_status(BWIFI_INTF_TYPE_T iftype,
                                      BWIFI_STATUS_T new_status)
{
    if (!STA_CHECK_INTF(iftype))
        return;

    TRACE(0, "[WIFI] %schange status: %s->%s\n",
          BWIFI_STA_STR(iftype),
          status2str[BWIFI_STATUS(sta, iftype)], status2str[new_status]);

    BWIFI_STATUS(sta, iftype) = new_status;
}

int bwifi_mgmt_set_ps_cfg(BWIFI_INTF_TYPE_T iftype, uint8_t ps)
{
    int ret;

    TRACE(0, "Set iftype=%d PS mode %d\n", iftype, ps);
    ret = BWIFI_HAL_API_CALL(ps_mode_set, iftype, ps);
    if (ret) {
        TRACE(0, "Failed to set PS mode!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

void bwifi_mgmt_change_status(BWIFI_INTF_TYPE_T iftype, BWIFI_STATUS_T new_status)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    if (!STA_CHECK_INTF(iftype))
        return;

    _bwifi_mgmt_change_status(iftype, new_status);

#ifdef __WIFI_PM__
    if (new_status == BWIFI_STATUS_GOT_IP)
        bwifi_mgmt_set_ps_cfg(iftype, BWIFI_PS_CFG(iftype));
    else if (new_status == BWIFI_STATUS_IDLE)
        bwifi_mgmt_set_ps_cfg(iftype, 1);
    else if (new_status == BWIFI_STATUS_CONNECTED || new_status == BWIFI_STATUS_DHCPING)
        bwifi_mgmt_set_ps_cfg(iftype, 0);
#endif

    if (new_status == BWIFI_STATUS_IDLE)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_DISCONNECTED;
    else if (new_status == BWIFI_STATUS_SCANNING || new_status == BWIFI_STATUS_ONLINE_SCANNING)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_SCANNING;
    else if (new_status == BWIFI_STATUS_CONNECTING)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTING;
    else if (new_status == BWIFI_STATUS_CONNECTED)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTED;
    else if (new_status == BWIFI_STATUS_GOT_IP)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_GOT_IP;
    else
        return;

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = iftype;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

void bwifi_mgmt_process_pending_req(struct bwifi_event *event)
{
    struct bwifi_req *req, *next;

    dlist_for_each_entry_safe(req, next, &bwifi_mgr.pending_reqs, struct bwifi_req, list) {
        if ((BIT(BWIFI_SYSTEM_EVENT_GET(event->event_id)) & req->wait_evts) == 0)
            continue;

        if (req->evt_cb) {
            if (req->evt_cb(req, event)) {
                dlist_del(&req->list);
                osSemaphoreRelease(req->cmd_sem);
                net_link_del_msg(&bwifi_mgr.link_mgr);
            }
        }
    }
}

#ifdef __SET_ARP_OFFLOAD__
static int _bwifi_mgmt_set_arp_offload(BWIFI_INTF_TYPE_T iftype, uint8_t enable)
{
    uint32_t ipv4_addr;
    int ret;

    if (iftype != WIFI_IF_STATION)
        return BWIFI_R_INVALID_ARG;

    ipv4_addr = enable ? BWIFI_CUR_IP(sta, iftype).ip : 0;

    TRACE(0, "%sset ARP offload addr[%s]\n", BWIFI_STA_STR(iftype), TR_IPV4(ipv4_addr));
    ret = BWIFI_HAL_API_CALL(set_arp_offload, ipv4_addr);
    if (ret) {
        TRACE(0, "Failed to set ARP offload!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}
#endif

#ifdef __SET_BROADCAST_FILTER__
static int _bwifi_mgmt_set_broadcast_filter(BWIFI_INTF_TYPE_T iftype, uint8_t enable)
{
    int ret;

    if (iftype != WIFI_IF_STATION)
        return BWIFI_R_INVALID_ARG;

    TRACE(0, "Set broadcast filter %s\n", enable ? "enable" : "disable");
    ret = BWIFI_HAL_API_CALL(set_broadcast_filter, enable);
    if (ret) {
        TRACE(0, "Failed to set broadcast filter!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
static int _bwifi_mgmt_set_arp_keep_alive(BWIFI_INTF_TYPE_T iftype, uint8_t enable)
{
    int ret;

    ret = BWIFI_HAL_API_CALL(set_arp_keepalive, iftype, enable);

    if (ret) {
        TRACE(0, "Failed to set keep alive!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}
#endif

static void _bwifi_mgmt_low_power_config(bool set)
{
    static bool cfg_status = false;
    POSSIBLY_UNUSED BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    if (cfg_status == set)
        return;

    cfg_status = set;

    if (set == true) {
#ifdef __SET_BROADCAST_FILTER__
        if (BWIFI_BC_FILTER_CFG(iftype) == 1)
            _bwifi_mgmt_set_broadcast_filter(iftype, 1);
#endif
#ifdef __SET_ARP_OFFLOAD__
        if (BWIFI_ARP_OFFLOAD_CFG(iftype) == 1
#ifdef __WIFI_SLEEP_ENABLE__
            || (BWIFI_ARP_OFFLOAD_CFG(iftype) == 0xFF)
#endif
            )
            _bwifi_mgmt_set_arp_offload(iftype, 1);
#endif
#ifdef __SET_ARP_KEEP_ALIVE__
        if (BWIFI_ARP_KEEP_ALIVE_CFG(iftype) == 1)
            _bwifi_mgmt_set_arp_keep_alive(iftype, 1);
#endif
    } else { /* clear */
#ifdef __SET_BROADCAST_FILTER__
        if (BWIFI_BC_FILTER_CFG(iftype) == 1)
            _bwifi_mgmt_set_broadcast_filter(iftype, 0);
#endif
#ifdef __SET_ARP_OFFLOAD__
        if (BWIFI_ARP_OFFLOAD_CFG(iftype) == 1
#ifdef __WIFI_SLEEP_ENABLE__
            || (BWIFI_ARP_OFFLOAD_CFG(iftype) == 0xFF)
#endif
            )
            _bwifi_mgmt_set_arp_offload(iftype, 0);
#endif
#ifdef __SET_ARP_KEEP_ALIVE__
        if (BWIFI_ARP_KEEP_ALIVE_CFG(iftype) == 1)
            _bwifi_mgmt_set_arp_keep_alive(iftype, 0);
#endif
    }
}

int bwifi_mgmt_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr)
{
    int ret;

    if (hdr == NULL)
        return BWIFI_R_INVALID_ARG;

    ret = BWIFI_HAL_API_CALL(ext_vendor_cmd, hdr);
    if (ret)
        TRACE(0, "Failed to execute vendor req, id=%d ret=%d\n", hdr->cmd_id, ret);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

static void _bwifi_mgmt_set_current_channel(BWIFI_INTF_TYPE_T iftype, uint8_t chan)
{
    if (!STA_CHECK_INTF(iftype))
        return;

    BWIFI_CUR_CHAN(sta, iftype) = chan;

#ifdef __P2P_MODE_SUPPORT__
    bwifi_mgmt_p2p_set_current_channel(chan);
#endif

    BWIFI_HAL_API_CALL(work_channel_notify, iftype, chan);
}

static int _bwifi_mgmt_set_ifa_addr(BWIFI_INTF_TYPE_T iftype, uint32_t *addr)
{
    int ret;

    ret = BWIFI_HAL_API_CALL(set_ifa_ip, iftype, addr);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    if (STA_CHECK_INTF(iftype)) {
        bwifi_mgmt_change_status(iftype, BWIFI_STATUS_GOT_IP);
        if (iftype == WIFI_IF_STATION)
            _bwifi_mgmt_low_power_config(true);
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (iftype == WIFI_IF_P2P) {
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
    }
#endif

    return BWIFI_R_OK;
}

/*******************************************************************************
 * ID: BWIFI_REQ_WIFI_INIT
 ******************************************************************************/

#ifdef __SNIFFER_MODE__
extern void bes_sniffer_rx_handler(const uint8_t *data, uint32_t length, int signal);
#endif
#ifdef CSI_REPORT
extern void csi_info_enqueue(const void *buf, uint32_t size, uint8_t isStbc);
#endif

#ifdef WIFI_BT_COEX_SUPPORT
static void _bwifi_mgmt_set_epta_param(int wifi_dur, int bt_dur, int mode)
{
    uint32_t value[3];
    struct coex_cmd_param param;

    /* Check if need to notify BT */
    if (mode & (1 << 12)) {
        BWIFI_SYSTEM_EVENT_T event = {0};

        mode &= ~(1 << 12);
        event.event_id = EVENT_COEX_MODE_CHANGE;
        event.event_info.coex_mode.mode = (mode & (1 << 10)) ? 1 : 0;

        bwifi_mgmt_send_event(&event);
    }

    value[0] = wifi_dur;
    value[1] = bt_dur;
    value[2] = mode;

    param.id = COEX_EPTA_CONFIG;
    param.value = value;
    param.len = sizeof(value) / sizeof(value[0]);

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

POSSIBLY_UNUSED
static int _bwifi_mgmt_coex_test_cmd(uint32_t *value, uint8_t len)
{
    struct coex_cmd_param param;

    if (!value || !len)
        return BWIFI_R_INVALID_ARG;

    if (value[0] == COEX_EPTA_CONFIG && len == 4)
        _bwifi_mgmt_set_epta_param(value[1], value[2], value[3]);

    param.id = COEX_TEST;
    param.value = value;
    param.len = len;

    return BWIFI_HAL_API_CALL(coex_cmd, &param);
}

/**
 * _bwifi_mgmt_coex_cfg_init - Collect macros from .mk and inject into Coex module
 */
static int _bwifi_mgmt_coex_cfg_init(void)
{
    uint32_t config_flags = 0;
    struct coex_cmd_param param;

#if COEX_FEAT_SOFTAP_CONN_PROT_ENABLE
    config_flags |= COEX_FEAT_FLAG_SOFTAP_CONN_PROT;
#endif

    param.id = COEX_FEAT_FLAG_SET;
    param.value = &config_flags;
    param.len = 1;

    return BWIFI_HAL_API_CALL(coex_cmd, &param);
}

#if defined(__COEX_MODE_HYBRID__)
static void _bwifi_mgmt_coex_hybrid_init(void)
{
    int ret;
    uint32_t param[3] = {0};

    /* COEX_CMD_ID_HYBRID:18 */
    param[0] = 18;
    /* 1: hybrid enable, 0: hybrid disable */
    param[1] = 1;
    /* hybrid rssi threshold */
    param[2] = WIFI_BT_COEX_HYBRID_RSSI_THRES;
    ret = _bwifi_mgmt_coex_test_cmd(param, ARRAY_SIZE(param));
    if (ret)
        TRACE(0, "COEX_MODE_HYBRID: bwifi_coex_test_cmd error %d", ret);

    /* Set COEX_MODE_FDD(1) */
    _bwifi_mgmt_set_epta_param(0, 0, 1);
}
#endif
#endif

static int _bwifi_mgmt_net_deinit(uint8_t flag)
{
    BWIFI_HAL_API_CALL(del_if, WIFI_IF_STATION);
    BWIFI_HAL_API_CALL(deinit, flag);

    return BWIFI_R_OK;
}

uint32_t g_wifi_hal_cap;
static void wifi_hal_capability_init(void)
{
    g_wifi_hal_cap = 0;

#ifdef __AP_MODE__
    g_wifi_hal_cap |= (1 << 0);
#endif

#ifdef ENABLE_FW_KEEP_ALIVE
    g_wifi_hal_cap |= (1 << 1);
#endif

#ifdef __SNIFFER_MODE__
    g_wifi_hal_cap |= (1 << 2);
#endif

#ifdef CSI_REPORT
    g_wifi_hal_cap |= (1 << 3);
#endif

#ifdef __P2P_MODE_SUPPORT__
    g_wifi_hal_cap |= (1 << 4);
#endif

#ifdef __SET_MULTICAST_FILTER__
    g_wifi_hal_cap |= (1 << 5);
#endif

#ifdef __SET_BROADCAST_FILTER__
    g_wifi_hal_cap |= (1 << 6);
#endif

#ifdef __SET_ARP_OFFLOAD__
    g_wifi_hal_cap |= (1 << 7);
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
    g_wifi_hal_cap |= (1 << 8);
#endif

#ifdef __SET_BEACON_FILTER__
    g_wifi_hal_cap |= (1 << 9);
#endif
}

/*
 * _bwifi_mgmt_net_init
 * mode: @ref enum ENUM_WIFI_RUN_MODE in wifi_def.h
 */
static int _bwifi_mgmt_net_init(uint8_t mode)
{
    BWIFI_HAL_API_CALL(event_cb_set, bwifi_mgmt_send_event);
    BWIFI_HAL_API_CALL(init, mode);
    BWIFI_HAL_API_CALL(add_if, WIFI_IF_STATION);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_wifi_init(struct bwifi_req *req)
{
    int ret = 0;

    if (bwifi_mgr.inited)
        return BWIFI_R_OK;

    wifi_hal_capability_init();

#if LWIP_ETHERNETIF
    BWIFI_HAL_API_CALL(data_recv_cb_set, ethernetif_input);
#endif
#ifdef __SNIFFER_MODE__
    BWIFI_HAL_API_CALL(sniffer_recv_cb_set, bes_sniffer_rx_handler);
#endif
#ifdef CSI_REPORT
    BWIFI_HAL_API_CALL(csi_recv_cb_set, csi_info_enqueue);
#endif

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    ret = _bwifi_mgmt_net_init(WIFI_RUN_NORMAL_MODE);
    if (ret) {
        TRACE(0, "net init fail\n");
        goto net_init_fail;
    }

#if LWIP_ETHERNETIF
    ret = bwifi_mgmt_lwip_init();
    if (ret) {
        TRACE(0, "lwip init fail\n");
        goto lwip_init_fail;
    }
#endif

#if LWIP_SUPPORT
#if LWIP_DHCP
    if (bwifi_mgmt_dhcp_timer_init(WIFI_IF_STATION) != BWIFI_R_OK) {
        TRACE(0, "dhcp timer init fail\n");
        ret = BWIFI_R_MEMORY_ERROR;
        goto dhcp_timer_fail;
    }
#endif
#endif

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    bwifi_mgmt_change_status(WIFI_IF_STATION, BWIFI_STATUS_IDLE);

#ifdef __P2P_MODE_SUPPORT__
    ret = bwifi_mgmt_p2p_init(NULL);
    if (ret) {
        TRACE(0, "p2p init fail\n");
        goto p2p_init_fail;
    }
#endif

#ifdef __STA_AUX_SUPPORT__
    ret = bwifi_mgmt_sta_aux_open(NULL);
    if (ret) {
        TRACE(0, "sta aux init fail\n");
        goto sta_aux_init_fail;
    }
#endif

#if defined(WIFI_BT_COEX_SUPPORT)
    _bwifi_mgmt_coex_cfg_init();
#if defined(__COEX_MODE_HYBRID__)
    _bwifi_mgmt_coex_hybrid_init();
#endif
#endif

#ifdef WIFI_ADD_EXT_VENDOR_IE
    wifi_ext_custom_ie_dev_cfg_init();
#endif

    bwifi_mgr.inited = true;

    return 0;

#ifdef __STA_AUX_SUPPORT__
    bwifi_mgmt_sta_aux_close(NULL);
sta_aux_init_fail:
#endif
#ifdef __P2P_MODE_SUPPORT__
    bwifi_mgmt_p2p_deinit(NULL);
p2p_init_fail:
#endif
#if LWIP_SUPPORT
#if LWIP_DHCP
    bwifi_mgmt_dhcp_timer_deinit(WIFI_IF_STATION);
dhcp_timer_fail:
#endif
#endif
#if LWIP_ETHERNETIF
    bwifi_mgmt_lwip_deinit();
lwip_init_fail:
#endif
    _bwifi_mgmt_net_deinit(0);
net_init_fail:
#if LWIP_ETHERNETIF
    BWIFI_HAL_API_CALL(data_recv_cb_set, NULL);
#endif
#ifdef __SNIFFER_MODE__
    BWIFI_HAL_API_CALL(sniffer_recv_cb_set, NULL);
#endif
#ifdef CSI_REPORT
    BWIFI_HAL_API_CALL(csi_recv_cb_set, NULL);
#endif

    bwifi_mgmt_change_status(WIFI_IF_STATION, BWIFI_STATUS_IDLE);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, HAL_CMU_FREQ_32K);

    bwifi_mgr.inited = false;

    return ret;
}

/*******************************************************************************
 * ID: BWIFI_REQ_WIFI_DEINIT
 ******************************************************************************/

static int bwifi_mgmt_wifi_deinit(struct bwifi_req *req)
{
    uint8_t flag = *((uint8_t *)req->in);

    if (!bwifi_mgr.inited)
        return BWIFI_R_OK;

    bwifi_mgr.inited = false;

#ifdef __P2P_MODE_SUPPORT__
    bwifi_mgmt_p2p_close(NULL);
    bwifi_mgmt_p2p_deinit(NULL);
#endif

#ifdef __STA_AUX_SUPPORT__
    bwifi_mgmt_sta_aux_close(NULL);
#endif

#ifdef __AP_MODE__
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_ON)
        _bwifi_mgmt_softap_stop();
#endif

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    if (BWIFI_STATUS(sta, WIFI_IF_STATION) >= BWIFI_STATUS_CONNECTED)
        bwifi_mgmt_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);

#if LWIP_DHCP
    bwifi_mgmt_dhcp_timer_deinit(WIFI_IF_STATION);
#endif

#endif /* LWIP_SUPPORT */
    bwifi_mgmt_lwip_deinit();
#endif /* LWIP_ETHERNETIF */

    _bwifi_mgmt_net_deinit(flag);

    _bwifi_mgmt_change_status(WIFI_IF_STATION, BWIFI_STATUS_IDLE);

    return BWIFI_R_OK;
}

/*******************************************************************************
 * ID: BWIFI_REQ_GET_STATUS
 ******************************************************************************/

/**
 * bwifi_mgmt_get_status - Status acquisition commands related to bwifi
 *
 * @req: Operation get command
 */
static int bwifi_mgmt_get_status(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    void *cfm = req->out;

    switch (req->sub_id) {
    case BWIFI_REQ_CUR_STATUS:
        switch (*((BWIFI_INTF_TYPE_T *)req->in)) {
        case WIFI_IF_STATION:
            *(BWIFI_STATUS_T *)cfm = BWIFI_STATUS(sta, WIFI_IF_STATION);
            break;
        case WIFI_IF_SOFTAP:
            *(BWIFI_SOFTAP_STATUS_T *)cfm = BWIFI_STATUS(ap, WIFI_IF_SOFTAP);
            break;
#ifdef __P2P_MODE_SUPPORT__
        case WIFI_IF_P2P:
            *(BWIFI_P2P_STATUS_T *)cfm = BWIFI_STATUS(p2p, WIFI_IF_P2P);
            break;
#endif
#ifdef __STA_AUX_SUPPORT__
        case WIFI_IF_STA_AUX:
            *(BWIFI_STATUS_T *)cfm = BWIFI_STATUS(sta, WIFI_IF_STA_AUX);
            break;
#endif
        default:
            ret = BWIFI_R_INVALID_ARG;
            break;
        }
        break;
    case BWIFI_REQ_STA_CONN_STATE:
        *(BWIFI_CONNECT_INTER_STATE *)cfm = BWIFI_CONN_STATE(sta, *((BWIFI_INTF_TYPE_T *)req->in));
        break;

    default:
        ret = BWIFI_R_INVALID_ARG;
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_NETWORK
 *******************************************************************************/

static int _bwifi_mgmt_add_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config)
{
    int ret;

    TRACE(0, "%s ssid:%s, passwd:%s, hidden:%d\n", __func__,
          TR_SSID(config->ssid, config->ssid_len),
          TR_PASSWD(config->passwd), config->hidden);

    ret = BWIFI_HAL_API_CALL(add_network, iftype, config);
    if (ret < 0) {
        TRACE(0, "add network config fail\n");
        return BWIFI_R_COMMON_FAIL;
    }

    TRACE(0, "add network config success, net_id:%d\n", ret);
    return BWIFI_R_OK;
}

static int bwifi_mgmt_add_network(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_network_config *config = in->argv[1];

    return _bwifi_mgmt_add_network(iftype, config);
}

static int bwifi_mgmt_modify_network(struct bwifi_req *req)
{
    int ret = -1;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_config_item *item = in->argv[1];

    ret = BWIFI_HAL_API_CALL(modify_network, iftype, item);
    if (ret == -1) {
        TRACE(0, "modify network config fail\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

static int bwifi_mgmt_get_networks(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_network_info *network = in->argv[1];
    int count = *((int *)in->argv[2]);

    return BWIFI_HAL_API_CALL(get_networks, iftype, network, count);
}

static int bwifi_mgmt_del_network(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_network_config *config = in->argv[1];

    if (config == NULL)
        TRACE(0, "%s all\n", __func__);
    else
        TRACE(0, "%s ssid:%s\n", __func__, TR_SSID(config->ssid, config->ssid_len));

    ret = BWIFI_HAL_API_CALL(del_network, iftype, config);
    if (ret) {
        TRACE(0, "delete network config fail, ret:%d\n", ret);
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_enable_network(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    int nid = *((int *)in->argv[1]);

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(enable_network, iftype, nid);
    if (ret) {
        TRACE(0, "enable network %d fail\n", nid);
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_enable_any_network(struct bwifi_req *req)
{
    int ret;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_networks, iftype, NULL, 0);
    if (ret == 0) {
        TRACE(0, "No saved network config\n");
        return BWIFI_R_CONN_NO_SSID_CONFIG;
    }

    BWIFI_HAL_API_CALL(enable_network, iftype, -1);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_conn_cfg_network(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_network_config *config = in->argv[1];

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

#ifdef __P2P_MODE_SUPPORT__
    ret = bwifi_mgmt_p2p_concurrent_check(NULL);
    if (ret != BWIFI_R_OK)
        return ret;
#endif

    BWIFI_HAL_API_CALL(disable_network, iftype, -1);
    ret = _bwifi_mgmt_add_network(iftype, config);
    if (ret < 0)
        return ret;

    return BWIFI_R_OK;
}

#ifdef IEEE8021X_SUPPORT
static int bwifi_mgmt_set_eap_config(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    POSSIBLY_UNUSED BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t *client_cert = in->argv[1];
    uint32_t *client_cert_len = in->argv[2];
    uint8_t *private_key = in->argv[3];
    uint32_t *private_key_len = in->argv[4];

    return BWIFI_HAL_API_CALL(eap_config_set, client_cert,
                              *client_cert_len, private_key,
                              *private_key_len);
}
#endif

/**
 * bwifi_mgmt_network_cmd - Network acquisition commands
 *
 * @req: Network command
 */
static int bwifi_mgmt_network_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_NETWORK_ADD:
        ret = bwifi_mgmt_add_network(req);
        break;
    case BWIFI_REQ_NETWORK_MOD:
        ret = bwifi_mgmt_modify_network(req);
        break;
    case BWIFI_REQ_NETWORK_GET:
        ret = bwifi_mgmt_get_networks(req);
        break;
    case BWIFI_REQ_NETWORK_DEL:
        ret = bwifi_mgmt_del_network(req);
        break;
    case BWIFI_REQ_NETWORK_ENABLE:
        ret = bwifi_mgmt_enable_network(req);
        break;
    case BWIFI_REQ_NETWORK_ENABLE_ANY:
        ret = bwifi_mgmt_enable_any_network(req);
        break;
    case BWIFI_REQ_NETWORK_CONN_CFG:
        ret = bwifi_mgmt_conn_cfg_network(req);
        break;
#ifdef IEEE8021X_SUPPORT
    case BWIFI_REQ_NETWORK_EAP_ADD:
        ret = bwifi_mgmt_set_eap_config(req);
        break;
#endif
    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_SCAN
 *******************************************************************************/

static int _bwifi_mgmt_scan_config_ext(struct bwifi_scan_config *scan_config)
{
    struct set_scan_param_ext req = {0};

    if (!scan_config)
        return BWIFI_R_INVALID_ARG;

    req.hdr.cmd_id  = SET_SCAN_PARAM_EXT;
    req.hdr.cmd_len = sizeof(struct set_scan_param_ext) -
                      sizeof(struct ext_vendor_cmd_info_hdr);

    req.max_probes        = scan_config->max_probes;
    req.probe_interval_ms = scan_config->probe_interval_ms;
    req.duration_ms       = scan_config->duration_ms;

    return bwifi_mgmt_ext_vendor_cmd(&req.hdr);
}

static int bwifi_mgmt_scan(struct bwifi_req *req)
{
    int ret = 0;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_scan_config *scan_config = in->argv[1];
    BWIFI_STATUS_T current_status;

    current_status = BWIFI_STATUS(sta, iftype);

    if (current_status != BWIFI_STATUS_IDLE &&
        current_status != BWIFI_STATUS_CONNECTED &&
        current_status != BWIFI_STATUS_GOT_IP) {
        PRINT_STATE_INFO(iftype, current_status);
        return BWIFI_R_STATUS_ERROR;
    }

    BWIFI_PREV_STATUS(sta, iftype) = current_status;

#ifdef __P2P_MODE_SUPPORT__
    /* Station connect AP shall stop p2p find,
     * not support station scan and p2p listen/find concurrent */
    bwifi_mgmt_p2p_stop_find(NULL);
    /* Low memory flush p2p scan result */
    bwifi_mgmt_p2p_flush(NULL);
#endif

    if (scan_config) {
        /* Check if any extra parameters need to be set before scan */
        if (scan_config->max_probes || scan_config->probe_interval_ms ||
            scan_config->duration_ms) {
            ret = _bwifi_mgmt_scan_config_ext(scan_config);
            if (ret != BWIFI_R_OK) {
                TRACE(0, "set extend scan param failed\n");
                return ret;
            }
        }
    }

    if (current_status == BWIFI_STATUS_IDLE)
        bwifi_mgmt_change_status(iftype, BWIFI_STATUS_SCANNING);
    else
        bwifi_mgmt_change_status(iftype, BWIFI_STATUS_ONLINE_SCANNING);

    if (scan_config)
        ret = BWIFI_HAL_API_CALL(config_scan, iftype, scan_config);
    else
        ret = BWIFI_HAL_API_CALL(start_scan, iftype);

    if (ret < 0) {
        TRACE(0, "%sscan request failed\n", BWIFI_STA_STR(iftype));
        bwifi_mgmt_change_status(iftype, BWIFI_PREV_STATUS(sta, iftype));
        return BWIFI_R_SCAN_REQ_FAIL;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_abort_scan(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    bool *cmd_start_scanning = req->out;

    *cmd_start_scanning = false;

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_ONLINE_SCANNING)
        return BWIFI_R_STATUS_ERROR;

    *cmd_start_scanning = true;

    return BWIFI_HAL_API_CALL(abort_scan, iftype);
}

static int bwifi_mgmt_get_scan_result(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    int count = *((int *)in->argv[1]);
    struct bwifi_bss_info *result = req->out;

    return BWIFI_HAL_API_CALL(get_scan_result, iftype, result, count);
}

static int bwifi_mgmt_flush_scan_result(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    return BWIFI_HAL_API_CALL(flush_scan_result, iftype);
}

#ifdef WIFI_SCHED_SCAN
/**
 * bwifi_mgmt_set_sched_scan - set sched scan plans and start or stop PNO
 *
 * @req: Sched scan command, argv[0]: iftype, argv[1]: start flag, argv[2]: plans string
 */
static int bwifi_mgmt_set_sched_scan(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    bool start = *((bool *)in->argv[1]);
    char *plans = in->argv[2];
    int ret = BWIFI_R_INVALID_ARG;

    ret = BWIFI_HAL_API_CALL(set_sched_scan, iftype, start, plans);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}
#endif /* WIFI_SCHED_SCAN */

/**
 * bwifi_mgmt_scan_cmd - Scan acquisition commands
 *
 * @req: Scan command
 */
static int bwifi_mgmt_scan_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_SCAN_SCAN:
        ret = bwifi_mgmt_scan(req);
        break;
    case BWIFI_REQ_SCAN_ABORT:
        ret = bwifi_mgmt_abort_scan(req);
        break;
    case BWIFI_REQ_SCAN_GET_RESULT:
        ret = bwifi_mgmt_get_scan_result(req);
        break;
    case BWIFI_REQ_SCAN_FLUSH_RESULT:
        ret = bwifi_mgmt_flush_scan_result(req);
        break;
#ifdef WIFI_SCHED_SCAN
    case BWIFI_REQ_SCAN_SET_SCHED_SCAN:
        ret = bwifi_mgmt_set_sched_scan(req);
        break;
#endif /* WIFI_SCHED_SCAN */

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_CONN
 *******************************************************************************/

static int bwifi_mgmt_disconnect(struct bwifi_req *req)
{
    int ret;
    BWIFI_STATUS_T prev_status;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    BWIFI_STATUS_T current_status;

    current_status = BWIFI_STATUS(sta, iftype);

    if (current_status < BWIFI_STATUS_CONNECTING) {
        PRINT_STATE_INFO(iftype, current_status);
        return BWIFI_R_STATUS_ERROR;
    }

    prev_status = current_status;
    bwifi_mgmt_change_status(iftype, BWIFI_STATUS_DISCONNECTING);

    /* If the disconnect request is sent successfully, wait for the disconnect to finish,
     * otherwise restore the Wi-Fi status. */
    ret = BWIFI_HAL_API_CALL(disconnect, iftype);
    if (ret < 0) {
        TRACE(0, "%sdisconnect request failed\n", BWIFI_STA_STR(iftype));
        bwifi_mgmt_change_status(iftype, prev_status);
        return BWIFI_R_DISC_FAIL;
    }

#if LWIP_SUPPORT
    bwifi_mgmt_net_link_status_change(iftype, LINK_DOWN);
#endif

    return BWIFI_R_OK;
}

static int bwifi_mgmt_connect(struct bwifi_req *req)
{
    int ret;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    bwifi_mgmt_change_status(iftype, BWIFI_STATUS_CONNECTING);

    ret = BWIFI_HAL_API_CALL(start_connect, iftype);
    if (ret != 1) {
        bwifi_mgmt_change_status(iftype, BWIFI_STATUS_IDLE);

        if (ret == 0) {
            TRACE(0, "connect request failed -- no suitable network to connect!!\n");
            ret = BWIFI_R_NO_SUITABLE_NETWORK;
        } else if (ret == -2) {
            TRACE(0, "connect request failed -- security mismatch!!\n");
            ret = BWIFI_R_INVALID_PASSWORD;
        } else {
            TRACE(0, "connect request failed\n");
            ret = BWIFI_R_CONN_REQ_FAIL;
        }

        return ret;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_connect_wps_pbc(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    bool pre_do = *((bool *)in->argv[1]);
    BWIFI_STATUS_T current_status;

    current_status = BWIFI_STATUS(sta, iftype);

    if (pre_do) {
        if (current_status != BWIFI_STATUS_IDLE) {
            PRINT_STATE_INFO(iftype, current_status);
            return BWIFI_R_STATUS_ERROR;
        }
    } else {
        uint8_t *bssid = in->argv[2];

        bwifi_mgmt_change_status(iftype, BWIFI_STATUS_WPS_CONNECTING);

        if (BWIFI_HAL_API_CALL(wps_connect, iftype, bssid))
            return BWIFI_R_WPS_REQ_FAIL;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_wps_bss_find(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_bss_info *scan_result = in->argv[1];

    return BWIFI_HAL_API_CALL(wps_bss_find, iftype, scan_result);
}

/**
 * bwifi_mgmt_conn_cmd - connection-related commands
 *
 * @req: connection-related command
 */
static int bwifi_mgmt_conn_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_CONN_DISCONNECT:
        ret = bwifi_mgmt_disconnect(req);
        break;
    case BWIFI_REQ_CONN_CONNECT:
        ret = bwifi_mgmt_connect(req);
        break;
    case BWIFI_REQ_CONN_WPS:
        ret = bwifi_mgmt_connect_wps_pbc(req);
        break;
    case BWIFI_REQ_CONN_WPS_BSS_FIND:
        ret = bwifi_mgmt_wps_bss_find(req);
        break;

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_OP_GET
 *******************************************************************************/

static int bwifi_mgmt_get_current_ssid(struct bwifi_req *req)
{
    int ret;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    struct bwifi_args *out = req->out;
    uint8_t *ssid = out->argv[0];
    uint8_t *ssid_len = out->argv[1];

    if (BWIFI_STATUS(sta, iftype) < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_ssid, iftype, ssid, ssid_len);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

static int _bwifi_mgmt_get_current_bssid(BWIFI_INTF_TYPE_T iftype, uint8_t *bssid)
{
    int ret;

    if (BWIFI_STATUS(sta, iftype) < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_bssid, iftype, bssid);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

static int bwifi_mgmt_get_current_bssid(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    uint8_t *bssid = req->out;

    return _bwifi_mgmt_get_current_bssid(iftype, bssid);
}

static int bwifi_mgmt_get_current_channel(struct bwifi_req *req)
{
    int ch = 0;
    POSSIBLY_UNUSED BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_CONNECTED)
        ch = BWIFI_CUR_CHAN(sta, iftype);

    return ch;
}

static int bwifi_mgmt_get_current_rate(struct bwifi_req *req)
{
    int rate = 1;
    POSSIBLY_UNUSED BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_CONNECTED)
        rate = BWIFI_HAL_API_CALL(get_current_rate);

    return rate;
}

static int bwifi_mgmt_get_station_linkinfo(struct bwifi_req *req)
{
    int ret = BWIFI_R_STATUS_ERROR;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t linkinfo_id = *((uint8_t *)in->argv[1]);
    void *info = req->out;
    uint8_t bssid[ETH_ALEN] = {0};
    uint8_t *mac_addr = NULL;

    if (iftype != WIFI_IF_STATION) {
        ret = _bwifi_mgmt_get_current_bssid(iftype, bssid);
        if (ret != BWIFI_R_OK)
            return ret;

        mac_addr = bssid;
    }

    if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_CONNECTED)
        ret = BWIFI_HAL_API_CALL(get_station_linkinfo, mac_addr, linkinfo_id, info);

    return (ret == BWIFI_R_OK) ? BWIFI_R_OK : BWIFI_R_COMMON_FAIL;
}

int bwifi_mgmt_get_dev_mac(BWIFI_INTF_TYPE_T iftype, uint8_t *addr)
{
    int ret;

    ret = BWIFI_HAL_API_CALL(get_dev_mac, iftype, addr);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}

static int bwifi_mgmt_get_dev_mac_req(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    uint8_t *addr = req->out;

    return bwifi_mgmt_get_dev_mac(iftype, addr);
}

static int bwifi_mgmt_get_country_code(struct bwifi_req *req)
{
    int ret;
    char *country = req->out;

    ret = BWIFI_HAL_API_CALL(get_country_code, country);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}

static int bwifi_mgmt_get_supported_chan_list(struct bwifi_req *req)
{
    int *chan_list = req->out;

    return BWIFI_HAL_API_CALL(get_supported_chan_list, chan_list);
}

static int bwifi_mgmt_get_tp_dbg_stats(struct bwifi_req *req)
{
    struct bwifi_tp_dbg_stats *stats = req->out;

    return BWIFI_HAL_API_CALL(get_tp_dbg_stats, stats);
}

static int bwifi_mgmt_get_lp_dbg_info(struct bwifi_req *req)
{
    struct bwifi_lp_dbg_info *info = req->out;

    return BWIFI_HAL_API_CALL(get_lp_dbg_info, info);
}

static int bwifi_mgmt_get_current_bss_capa(struct bwifi_req *req)
{
    int ret;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    struct bwifi_bss_capa *capa = req->out;

    if (BWIFI_STATUS(sta, iftype) < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO(iftype, BWIFI_STATUS(sta, iftype));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_bss_capa, iftype, capa);

    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

/**
 * bwifi_mgmt_op_get - Operation get commands related to WPA and driver
 *
 * @req: Operation get command
 */
static int bwifi_mgmt_op_get(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_GET_SSID:
        ret = bwifi_mgmt_get_current_ssid(req);
        break;
    case BWIFI_REQ_GET_BSSID:
        ret = bwifi_mgmt_get_current_bssid(req);
        break;
    case BWIFI_REQ_GET_CHAN:
        ret = bwifi_mgmt_get_current_channel(req);
        break;
    case BWIFI_REQ_GET_RATE:
        ret = bwifi_mgmt_get_current_rate(req);
        break;
    case BWIFI_REQ_GET_LINKINFO:
        ret = bwifi_mgmt_get_station_linkinfo(req);
        break;
    case BWIFI_REQ_GET_DEV_MAC:
        ret = bwifi_mgmt_get_dev_mac_req(req);
        break;
    case BWIFI_REQ_GET_COUNTRY:
        ret = bwifi_mgmt_get_country_code(req);
        break;
    case BWIFI_REQ_GET_SUPP_CHAN_LIST:
        ret = bwifi_mgmt_get_supported_chan_list(req);
        break;
    case BWIFI_REQ_GET_TP_DBG_STATS:
        ret = bwifi_mgmt_get_tp_dbg_stats(req);
        break;
    case BWIFI_REQ_GET_LP_DBG_INFO:
        ret = bwifi_mgmt_get_lp_dbg_info(req);
        break;
    case BWIFI_REQ_GET_BSS_CAPA:
        ret = bwifi_mgmt_get_current_bss_capa(req);
        break;
#ifdef __P2P_MODE_SUPPORT__
    case BWIFI_REQ_GET_P2P_GO_CLIS:
    case BWIFI_REQ_GET_P2P_GC_BSSID:
    case BWIFI_REQ_GET_P2P_GO_RSSI:
    case BWIFI_REQ_GET_P2P_LINKINFO:
    case BWIFI_REQ_GET_P2P_ROLE:
    case BWIFI_REQ_GET_P2P_BSS_CAPA:
        ret = bwifi_mgmt_p2p_op_get(req);
        break;
#endif

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_OP_SET
 *******************************************************************************/

static int bwifi_mgmt_set_country_code(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    char *country = req->in;

    if (BWIFI_STATUS(sta, WIFI_IF_STATION) != BWIFI_STATUS_IDLE
#ifdef __AP_MODE__
        || BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_OFF
#endif
#ifdef __P2P_MODE_SUPPORT__
        || bwifi_mgmt_p2p_is_open()
#endif
    ) {
        TRACE(0, "STA or SoftAP or P2P is not IDLE, reject to set country code!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(set_country_code, country);
    if (ret)
        ret = BWIFI_R_COMMON_FAIL;

    return ret;
}

static int bwifi_mgmt_set_ifa_ps_cfg(struct bwifi_req *req)
{
    bool allow_set = false;
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t ps = *((uint8_t *)in->argv[1]);

    if (iftype == WIFI_IF_STATION &&
        BWIFI_STATUS(sta, WIFI_IF_STATION) == BWIFI_STATUS_GOT_IP) {
        allow_set = true;
#if defined(__AP_MODE__) && defined(__WIFI_PM_EXTEND__)
    } else if (iftype == WIFI_IF_SOFTAP &&
               BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_ON) {
        allow_set = true;
#endif
#ifdef __P2P_MODE_SUPPORT__
    } else if (iftype == WIFI_IF_P2P &&
               (BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_GO_DHCPD ||
                BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_GOT_IP)) {
        allow_set = true;
#endif
    }

    if (allow_set)
        ret = bwifi_mgmt_set_ps_cfg(iftype, ps);

    if (ret == BWIFI_R_OK)
        BWIFI_PS_CFG(iftype) = ps;

    return ret;
}

static int bwifi_mgmt_set_txq_params(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct txq_params_set_req *txq_req = req->in;

    if (txq_req->iftype == WIFI_IF_STATION &&
        BWIFI_STATUS(sta, WIFI_IF_STATION) < BWIFI_STATUS_CONNECTED)
        ret = BWIFI_R_STATUS_ERROR;
#ifdef __AP_MODE__
    else if (txq_req->iftype == WIFI_IF_SOFTAP &&
             BWIFI_STATUS(ap, WIFI_IF_SOFTAP) < BWIFI_SOFTAP_STATUS_ON)
        ret = BWIFI_R_STATUS_ERROR;
#endif
#ifdef __P2P_MODE_SUPPORT__
    else if (txq_req->iftype == WIFI_IF_P2P) {
        uint8_t p2p_role = bwifi_mgmt_p2p_get_p2p_role();
        if ((p2p_role == BWIFI_P2P_GC_ID &&
             BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_GOT_IP) ||
            (p2p_role == BWIFI_P2P_GO_ID &&
             BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_GO_DHCPD)) {
            ret = BWIFI_R_STATUS_ERROR;
        }
    }
#endif

    if (ret)
        return ret;

    return bwifi_mgmt_ext_vendor_cmd(&txq_req->hdr);
}

static int bwifi_mgmt_set_ps_cfg_req(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t ps = *((uint8_t *)in->argv[1]);

    return bwifi_mgmt_set_ps_cfg(iftype, ps);
}

static int bwifi_mgmt_set_fix_rate(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    const uint8_t *addr = in->argv[0];
    uint32_t fix_rate_idx = *((uint32_t *)in->argv[1]);

    return BWIFI_HAL_API_CALL(data_rate_set, addr, fix_rate_idx);
}

static int bwifi_mgmt_set_wpa_log_level(struct bwifi_req *req)
{
    char *level = req->in;

    return BWIFI_HAL_API_CALL(set_wpa_log_level, level);
}

static int bwifi_mgmt_set_probe_req_filter(struct bwifi_req *req)
{
    bool enable = *((bool *)req->in);

    return BWIFI_HAL_API_CALL(set_probe_req_filter, enable);
}

static int bwifi_mgmt_set_bcn_prefin(struct bwifi_req *req)
{
    struct bwifi_beacon_pre_finish_req *bcn_req = req->in;

    return BWIFI_HAL_API_CALL(bcn_prefin, bcn_req);
}

static int bwifi_mgmt_enable_rate_stats(struct bwifi_req *req)
{
    bool enable = *((bool *)req->in);

    return BWIFI_HAL_API_CALL(rate_stats_en, enable);
}

/**
 * bwifi_mgmt_op_set - operation commands related to WPA and driver settings
 *
 * @req: operation set command
 */
static int bwifi_mgmt_op_set(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_SET_COUNTRY:
        ret = bwifi_mgmt_set_country_code(req);
        break;
    case BWIFI_REQ_SET_IF_PS_CFG:
        ret = bwifi_mgmt_set_ifa_ps_cfg(req);
        break;
    case BWIFI_REQ_SET_TXQ_PARAMS:
        ret = bwifi_mgmt_set_txq_params(req);
        break;
    case BWIFI_REQ_SET_PS_CFG:
        ret = bwifi_mgmt_set_ps_cfg_req(req);
        break;
    case BWIFI_REQ_SET_FIX_RATE:
        ret = bwifi_mgmt_set_fix_rate(req);
        break;
    case BWIFI_REQ_SET_WPA_LOG_LVL:
        ret = bwifi_mgmt_set_wpa_log_level(req);
        break;
    case BWIFI_REQ_SET_PROBE_REQ_FLT:
        ret = bwifi_mgmt_set_probe_req_filter(req);
        break;
    case BWIFI_REQ_SET_BCN_PREFIN:
        ret = bwifi_mgmt_set_bcn_prefin(req);
        break;
    case BWIFI_REQ_ENABLE_RATE_STATS:
        ret = bwifi_mgmt_enable_rate_stats(req);
        break;
#ifdef __P2P_MODE_SUPPORT__
    case BWIFI_REQ_SET_P2P_WD_SSID:
    case BWIFI_REQ_SET_P2P_FLAG:
    case BWIFI_REQ_SET_P2P_2G_HT40:
    case BWIFI_REQ_SET_P2P_5G_HT40:
    case BWIFI_REQ_SET_P2P_WPS_METHOD:
    case BWIFI_REQ_SET_P2P_NAME:
    case BWIFI_REQ_SET_P2P_DEV_TYPE:
    case BWIFI_REQ_SET_P2P_SEC_DEV_TYPE:
    case BWIFI_REQ_SET_P2P_MOD_NAME:
    case BWIFI_REQ_SET_P2P_PERSIST_GO:
        ret = bwifi_mgmt_p2p_op_set(req);
        break;
#endif

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_SET_CB
 *******************************************************************************/

static int bwifi_mgmt_set_eth_input_cb(struct bwifi_req *req)
{
    eth_input_handler cb = req->in;

    return BWIFI_HAL_API_CALL(data_recv_cb_set, cb);
}

static int bwifi_mgmt_radar_detected_info_cb_set(struct bwifi_req *req)
{
    radar_detected_info_recv_handler cb = req->in;

    return BWIFI_HAL_API_CALL(radar_detected_recv_cb_set, cb);
}

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
static int bwifi_mgmt_tx_data_frame_ack_cb_set(struct bwifi_req *req)
{
    wifi_tx_data_frame_ack_handler cb = req->in;

    return BWIFI_HAL_API_CALL(tx_data_frame_ack_cb_set, cb);
}
#endif

#ifdef WIFI_TX_PKTLOSS_IND
static int bwifi_mgmt_tx_pktloss_cb_set(struct bwifi_req *req)
{
    wifi_tx_pktloss_info_handler cb = req->in;

    return BWIFI_HAL_API_CALL(tx_pktloss_cb_set, cb);
}
#endif

#ifdef __WIFI_RM_EXTEND__
static int bwifi_mgmt_rm_result_cb_set(struct bwifi_req *req)
{
    wifi_rm_result_recv_handler cb = req->in;

    return BWIFI_HAL_API_CALL(rm_result_cb_set, cb);
}
#endif

static int bwifi_mgmt_bcn_q_tx_done_cb_set(struct bwifi_req *req)
{
    wifi_mac_bcn_q_tx_done_handler cb = req->in;

    return BWIFI_HAL_API_CALL(bcn_q_tx_done_cb_set, cb);
}

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
static int bwifi_mgmt_spurious_frame_recv_cb_set(struct bwifi_req *req)
{
    spurious_frame_recv_handler cb = req->in;

    return BWIFI_HAL_API_CALL(spurious_frame_recv_cb_set, cb);
}
#endif

static int bwifi_mgmt_reg_mgmt_recv_cb_set(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    wifi_mgmt_recv_handler cb = in->argv[0];
    uint16_t *subscribe_types = in->argv[1];

    return BWIFI_HAL_API_CALL(mgmt_recv_cb_set, cb, *subscribe_types);
}

/**
 * bwifi_mgmt_set_cb - CB-related commands
 *
 * @req: CB command
 */
static int bwifi_mgmt_set_cb(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_SET_ETH_INPUT_CB:
        ret = bwifi_mgmt_set_eth_input_cb(req);
        break;
    case BWIFI_REQ_SET_RADAR_DETECT_CB:
        ret = bwifi_mgmt_radar_detected_info_cb_set(req);
        break;
#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
    case BWIFI_REQ_SET_TX_ACK_CB:
        ret = bwifi_mgmt_tx_data_frame_ack_cb_set(req);
        break;
#endif
#ifdef WIFI_TX_PKTLOSS_IND
    case BWIFI_REQ_SET_TX_PKTLOSS_CB:
        ret = bwifi_mgmt_tx_pktloss_cb_set(req);
        break;
#endif
#ifdef __WIFI_RM_EXTEND__
    case BWIFI_REQ_RM_RESULT_CB:
        ret = bwifi_mgmt_rm_result_cb_set(req);
        break;
#endif
    case BWIFI_REQ_SET_BCN_Q_TX_DONE_CB:
        ret = bwifi_mgmt_bcn_q_tx_done_cb_set(req);
        break;
#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
    case BWIFI_REQ_SET_SPUR_FRM_RECV_CB:
        ret = bwifi_mgmt_spurious_frame_recv_cb_set(req);
        break;
#endif
    case BWIFI_REQ_SET_MGMT_RECV_CB:
        ret = bwifi_mgmt_reg_mgmt_recv_cb_set(req);
        break;

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_SOFTAP
 *******************************************************************************/

#ifdef __AP_MODE__
static int bwifi_mgmt_softap_start(struct bwifi_req *req)
{
    int ret;

#ifdef __P2P_MODE_SUPPORT__
    /* Open softap shall close p2p mode, softap and p2p are not concurrent */
    if (bwifi_mgmt_p2p_is_open()) {
        TRACE(0, "Softap start rejected since P2P is open!\n");
        return BWIFI_R_STATUS_ERROR;
    }
#endif

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_OFF) {
        TRACE(0, "Softap already started!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    ret = BWIFI_HAL_API_CALL(softap_start);
    if (ret) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
        return BWIFI_R_COMMON_FAIL;
    }

#if LWIP_ETHERNETIF
#if defined(SOFTAP_USE_STA_MAC)
    // Deinitialize the WIFI_IF_STATION netif
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_STATION);
#endif
    bwifi_mgmt_lwip_netif_init(WIFI_IF_SOFTAP);
#if LWIP_SUPPORT
    bwifi_mgmt_dhcpd_start(WIFI_IF_SOFTAP);
#endif
#endif

    return BWIFI_R_OK;
}

static int bwifi_mgmt_softap_disconnect_sta(struct bwifi_req *req)
{
    uint8_t *mac_addr = req->in;

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF) {
        TRACE(0, "Softap is not start!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    if (!BWIFI_HAL_API_CALL(softap_disconnect_sta, mac_addr))
        TRACE(0, "bwifi softap disconnect station success\n");

    return BWIFI_R_OK;
}

static void _bwifi_mgmt_softap_stop(void)
{
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    bwifi_mgmt_dhcpd_stop(WIFI_IF_SOFTAP);
#endif
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_SOFTAP);
#if defined(SOFTAP_USE_STA_MAC)
    // Reinitialize the WIFI_IF_STATION netif
    bwifi_mgmt_lwip_netif_init(WIFI_IF_STATION);
#endif
#endif

    BWIFI_HAL_API_CALL(softap_stop);
}

static int bwifi_mgmt_softap_stop(struct bwifi_req *req)
{
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON) {
        TRACE(0, "Softap already stopped!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    _bwifi_mgmt_softap_stop();

    return BWIFI_R_OK;
}

static int bwifi_mgmt_set_softap_config(struct bwifi_req *req)
{
    struct bwifi_ap_info *softap_cfg = req->in;

    return BWIFI_HAL_API_CALL(softap_config_set, softap_cfg);
}

static int bwifi_mgmt_set_softap_max_sta_num(struct bwifi_req *req)
{
    int sta_num = *((int *)req->in);

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_ON)
        return BWIFI_R_STATUS_ERROR;

    return BWIFI_HAL_API_CALL(softap_peer_num_set, sta_num);
}

static int bwifi_mgmt_add_softap_vendor_elements(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    const uint8_t *ie = in->argv[0];
    size_t ie_len = *((size_t *)in->argv[1]);

    return BWIFI_HAL_API_CALL(softap_vendor_elements_set, ie, ie_len);
}

static int bwifi_mgmt_vdr_onoff_beacon(struct bwifi_req *req)
{
    bool enable = *((bool *)req->in);
    struct wifi_adhoc_req adhoc_req = {0};

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON)
        return BWIFI_R_STATUS_ERROR;

    adhoc_req.hdr.cmd_id = SOFTAP_CHANGE_BEACONING;
    adhoc_req.hdr.cmd_len = sizeof(adhoc_req) - sizeof(adhoc_req.hdr);
    adhoc_req.bcn_enable = enable;

    return bwifi_mgmt_ext_vendor_cmd(&adhoc_req.hdr);
}

static int bwifi_mgmt_softap_get_station_list(struct bwifi_req *req)
{
    int num;
    struct bwifi_args *out = req->out;
    struct bwifi_mac_addr *mac_list = out->argv[0];
    int *count = out->argv[1];

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON)
        return BWIFI_R_STATUS_ERROR;

    num = BWIFI_HAL_API_CALL(softap_peer_query, mac_list, *count);
    if (num < 0) {
        TRACE(0, "Failed to get softap's station list!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    *count = num;

    return BWIFI_R_OK;
}

static int bwifi_mgmt_softap_get_sta_linkinfo(struct bwifi_req *req)
{
    int ret;
    uint8_t *mac_addr = req->in;
    void *info = req->out;

    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON)
        return BWIFI_R_STATUS_ERROR;

    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, mac_addr, ALLINFO, info);
    if (ret != 0)
        ret = BWIFI_R_COMMON_FAIL;

    return ret;
}

static int bwifi_mgmt_softap_wait_idle(struct bwifi_req *req)
{
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF) {
        bool *softap_close = req->evt_ret;

        *softap_close = true;

        /* Skip waiting */
        req->wait_evts = 0;
    }

    return BWIFI_R_OK;
}

/**
 * bwifi_mgmt_softap_cmd - softap related commands
 *
 * @req: softap command
 */
static int bwifi_mgmt_softap_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_SOFTAP_START_AP:
        ret = bwifi_mgmt_softap_start(req);
        break;
    case BWIFI_REQ_SOFTAP_DISCONN_STA:
        ret = bwifi_mgmt_softap_disconnect_sta(req);
        break;
    case BWIFI_REQ_SOFTAP_STOP_AP:
        ret = bwifi_mgmt_softap_stop(req);
        break;
    case BWIFI_REQ_SOFTAP_SET_CFG:
        ret = bwifi_mgmt_set_softap_config(req);
        break;
    case BWIFI_REQ_SOFTAP_SET_MAX_STA_NUM:
        ret = bwifi_mgmt_set_softap_max_sta_num(req);
        break;
    case BWIFI_REQ_SOFTAP_ADD_VDR_IE:
        ret = bwifi_mgmt_add_softap_vendor_elements(req);
        break;
    case BWIFI_REQ_SOFTAP_BCN_ONOFF:
        ret = bwifi_mgmt_vdr_onoff_beacon(req);
        break;
    case BWIFI_REQ_SOFTAP_GET_STA_LIST:
        ret = bwifi_mgmt_softap_get_station_list(req);
        break;
    case BWIFI_REQ_SOFTAP_GET_LINKINFO:
        ret = bwifi_mgmt_softap_get_sta_linkinfo(req);
        break;
    case BWIFI_REQ_SOFTAP_WAIT_IDLE:
        ret = bwifi_mgmt_softap_wait_idle(req);
        break;

    default:
        break;
    }

    return ret;
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_SWITCH_CHANNEL
 *******************************************************************************/

static int bwifi_mgmt_switch_channel(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t prim20_channel = *((uint8_t *)in->argv[1]);
    uint8_t bandwidth = *((uint8_t *)in->argv[2]);
    uint8_t csa_count = *((uint8_t *)in->argv[3]);
    bool is_6ghz = *((bool *)in->argv[4]);

    ret = BWIFI_HAL_API_CALL(channel_switch, iftype, prim20_channel, bandwidth, csa_count, is_6ghz);
    if (ret) {
        TRACE(0, "Failed to switch channel\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

/********************************************************************************
 * ID: BWIFI_REQ_SEND_MGMT_FRAME
 *******************************************************************************/

static int bwifi_mgmt_send_mgmt_frame(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    const uint8_t *data = in->argv[1];
    size_t len = *((size_t *)in->argv[2]);
    int noack = *((int *)in->argv[3]);
    uint8_t chan = *((uint8_t *)in->argv[4]);

    if (iftype == WIFI_IF_STATION) {
        if (BWIFI_STATUS(sta, WIFI_IF_STATION) < BWIFI_STATUS_CONNECTED)
            ret = BWIFI_R_STATUS_ERROR;
    } else if (iftype == WIFI_IF_SOFTAP) {
        if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF)
            ret = BWIFI_R_STATUS_ERROR;
    } else {
        ret = BWIFI_R_INVALID_ARG;
    }

    if (ret)
        return ret;

    ret = BWIFI_HAL_API_CALL(send_mgmt_frame, iftype, data, len, noack, chan);
    if (ret) {
        TRACE(0, "Failed to send mgmt frame!\n");
        ret = BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_PS
 *******************************************************************************/

static int bwifi_mgmt_noa_request(struct bwifi_req *req)
{
    bool allow_set = false;
    int ret;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_noa_config *config = in->argv[1];

    do {
#if defined(__AP_MODE__) && defined(__WIFI_PM_EXTEND__)
        if (iftype == WIFI_IF_SOFTAP &&
            BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_ON) {
            allow_set = true;
            break;
        }
#endif
#ifdef __P2P_MODE_SUPPORT__
        if (iftype == WIFI_IF_P2P &&
            (BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_GO_DHCPD)) {
            allow_set = true;
            break;
        }
#endif
    } while (0);

    if (!allow_set)
        return BWIFI_R_STATUS_ERROR;

    ret = BWIFI_HAL_API_CALL(noa_request, iftype, config);
    if (ret < 0) {
        TRACE(0, "NOA request on iftype %d failed, ret:%d\n", iftype, ret);
        ret = BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

static int bwifi_mgmt_twt_setup(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    const uint8_t *addr = in->argv[0];
    uint8_t setup_type = *((uint8_t *)in->argv[1]);
    struct bwifi_twt_config *config = in->argv[2];

    if (BWIFI_STATUS(sta, WIFI_IF_STATION) < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO(WIFI_IF_STATION, BWIFI_STATUS(sta, WIFI_IF_STATION));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(twt_setup, addr, setup_type, config);
    if (ret < 0) {
        TRACE(0, "TWT setup request failed, ret:%d\n", ret);
        ret = BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

static int bwifi_mgmt_twt_teardown(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    const uint8_t *addr = in->argv[0];
    uint8_t flow_id = *((uint8_t *)in->argv[1]);
    int ret;

    if (BWIFI_STATUS(sta, WIFI_IF_STATION) < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO(WIFI_IF_STATION, BWIFI_STATUS(sta, WIFI_IF_STATION));
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(twt_teardown, addr, flow_id);
    if (ret < 0) {
        TRACE(0, "TWT teardown request failed, ret:%d\n", ret);
        ret = BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

#ifdef ENABLE_FW_KEEP_ALIVE
static int bwifi_mgmt_set_ip_alive(struct bwifi_req *req)
{
    struct ip_alive_param *paras = req->in;

    return BWIFI_HAL_API_CALL(set_ip_alive, paras);
}
#endif

#ifdef __SET_MULTICAST_FILTER__
static int bwifi_mgmt_set_multicast_filter(struct bwifi_req *req)
{
    struct multicast_filter_param *paras = req->in;

    return BWIFI_HAL_API_CALL(set_multicast_filter, paras);
}
#endif

#ifdef __SET_BEACON_FILTER__
static int bwifi_mgmt_set_beacon_filter(struct bwifi_req *req)
{
    bool enable = *((bool *)req->in);

    return BWIFI_HAL_API_CALL(set_beacon_filter, enable);
}
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
static int bwifi_mgmt_set_arp_keep_alive(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t enable = *((uint8_t *)in->argv[1]);

    if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP)
        ret = _bwifi_mgmt_set_arp_keep_alive(iftype, enable);

    if (ret == BWIFI_R_OK)
        BWIFI_ARP_KEEP_ALIVE_CFG(iftype) = enable;

    return ret;
}
#endif

#ifdef __SET_BROADCAST_FILTER__
static int bwifi_mgmt_set_broadcast_filter(struct bwifi_req *req)
{
    int ret = 0;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t enable = *((uint8_t *)in->argv[1]);

    if (iftype != WIFI_IF_STATION)
        return BWIFI_R_INVALID_ARG;

    if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP)
        ret = _bwifi_mgmt_set_broadcast_filter(iftype, enable);

    if (ret == BWIFI_R_OK)
        BWIFI_BC_FILTER_CFG(iftype) = enable;

    return ret;
}
#endif

#ifdef __SET_ARP_OFFLOAD__
static int bwifi_mgmt_set_arp_offload(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t enable = *((uint8_t *)in->argv[1]);
    uint8_t ext_flag = *((uint8_t *)in->argv[2]);
    uint32_t ipv4_addr = *((uint32_t *)in->argv[3]);

    if (iftype != WIFI_IF_STATION)
        return BWIFI_R_INVALID_ARG;

    if (ext_flag) {
        TRACE(0, "Set ARP offload addr[%s]\n", TR_IPV4(ipv4_addr));
        ret = BWIFI_HAL_API_CALL(set_arp_offload, ipv4_addr);
        if (ret)
            TRACE(0, "Failed to set ARP offload!\n");

        return ret;
    }

    if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP)
        ret = _bwifi_mgmt_set_arp_offload(iftype, enable);

    if (ret == BWIFI_R_OK)
        BWIFI_ARP_OFFLOAD_CFG(iftype) = enable;

    return ret;
}
#endif

/**
 * bwifi_mgmt_ps - PS related commands
 *
 * @req: PS command
 */
static int bwifi_mgmt_ps(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_PS_NOA_REQ:
        ret = bwifi_mgmt_noa_request(req);
        break;
    case BWIFI_REQ_PS_TWT_SETUP:
        ret = bwifi_mgmt_twt_setup(req);
        break;
    case BWIFI_REQ_PS_TWT_TEARDOWN:
        ret = bwifi_mgmt_twt_teardown(req);
        break;
#ifdef ENABLE_FW_KEEP_ALIVE
    case BWIFI_REQ_PS_SET_IP_ALIVE:
        ret = bwifi_mgmt_set_ip_alive(req);
        break;
#endif
#ifdef __SET_MULTICAST_FILTER__
    case BWIFI_REQ_PS_SET_MC_FLT:
        ret = bwifi_mgmt_set_multicast_filter(req);
        break;
#endif
#ifdef __SET_BEACON_FILTER__
    case BWIFI_REQ_PS_SET_BCN_FLT:
        ret = bwifi_mgmt_set_beacon_filter(req);
        break;
#endif
#ifdef __SET_ARP_KEEP_ALIVE__
    case BWIFI_REQ_PS_SET_ARP_ALIVE:
        ret = bwifi_mgmt_set_arp_keep_alive(req);
        break;
#endif
#ifdef __SET_BROADCAST_FILTER__
    case BWIFI_REQ_PS_SET_BC_FILTER:
        ret = bwifi_mgmt_set_broadcast_filter(req);
        break;
#endif
#ifdef __SET_ARP_OFFLOAD__
    case BWIFI_REQ_PS_SET_ARP_OFFLOAD:
        ret = bwifi_mgmt_set_arp_offload(req);
        break;
#endif
    case BWIFI_REQ_PS_GET_PS_CFG:
        ret = BWIFI_PS_CFG(*((BWIFI_INTF_TYPE_T *)req->in));
        break;

    default:
        break;
    }

    return ret;
}

/*******************************************************************************
 * ID: BWIFI_REQ_RESET
 ******************************************************************************/

static int bwifi_mgmt_reset(struct bwifi_req *req)
{
    int ret;
    POSSIBLY_UNUSED int reset_type = *((int *)req->in);

    if (!bwifi_mgr.inited)
        return BWIFI_R_NOT_INITED;

#ifdef __AP_MODE__
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_ON)
        _bwifi_mgmt_softap_stop();
#endif

#ifdef __P2P_MODE_SUPPORT__
    bwifi_mgmt_p2p_close(NULL);
#endif

#ifdef __STA_AUX_SUPPORT__
    bwifi_mgmt_sta_aux_close(NULL);
#endif

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    if (BWIFI_STATUS(sta, WIFI_IF_STATION) >= BWIFI_STATUS_CONNECTED)
        bwifi_mgmt_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
#endif

#if !(defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG))
    /* Stack v2 remove and free all netifs in driver during reset
     * so we should deinit the default netif first to prevent
     * unexpected lwip operations.
     */
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_STATION);
#endif
#endif

#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    if (reset_type != UMAC_CRASH) {
        BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
    } else {
        //TODO: report DISCONNECTED event directly?
    }
#endif

    BWIFI_HAL_API_CALL(del_if, WIFI_IF_STATION);
    ret = BWIFI_HAL_API_CALL(reset);
    BWIFI_HAL_API_CALL(add_if, WIFI_IF_STATION);

#if LWIP_ETHERNETIF
#if !(defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG))
    /*
     * Stack v2 malloc and re-add all netifs in driver after reset,
     * fetch the new one and initialize again.
     */
    bwifi_mgmt_lwip_netif_init(WIFI_IF_STATION);
#endif
#endif

#ifdef WIFI_BT_COEX_SUPPORT
    _bwifi_mgmt_coex_cfg_init();
#endif

#ifdef __STA_AUX_SUPPORT__
    bwifi_mgmt_sta_aux_open(NULL);
#endif

    bwifi_mgmt_change_status(WIFI_IF_STATION, BWIFI_STATUS_IDLE);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

/********************************************************************************
 * ID: BWIFI_REQ_POWER_ON
 *******************************************************************************/

static int bwifi_mgmt_power_on(struct bwifi_req *req)
{
    int ret;
    uint8_t onoff = *((uint8_t *)req->in);
    bool *notify_disconn = req->out;

    *notify_disconn = false;

    if (!bwifi_mgr.inited)
        return BWIFI_R_NOT_INITED;

    if (onoff && BWIFI_STATUS(sta, WIFI_IF_STATION) != BWIFI_STATUS_IDLE)
        return BWIFI_R_STATUS_ERROR;

    if (!onoff && BWIFI_STATUS(sta, WIFI_IF_STATION) >= BWIFI_STATUS_CONNECTED) {
        BWIFI_STATUS(sta, WIFI_IF_STATION) = BWIFI_STATUS_IDLE;

#if LWIP_SUPPORT
        bwifi_mgmt_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
#endif

        *notify_disconn = true;
    }

    ret = BWIFI_HAL_API_CALL(power_on, onoff);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

/********************************************************************************
 * ID: BWIFI_REQ_EXT_VDR_CMD
 *******************************************************************************/

static int bwifi_mgmt_ext_vendor_cmd_req(struct bwifi_req *req)
{
    return bwifi_mgmt_ext_vendor_cmd(req->in);
}

/********************************************************************************
 * ID: BWIFI_REQ_COEX
 *******************************************************************************/

static int bwifi_mgmt_coex_cmd(struct bwifi_req *req)
{
    struct coex_cmd_param *param = req->in;

    return BWIFI_HAL_API_CALL(coex_cmd, param);
}

/********************************************************************************
 * ID: BWIFI_REQ_SNIFFER
 *******************************************************************************/

#ifdef __SNIFFER_MODE__
static int bwifi_mgmt_set_sniffer_recv_cb(struct bwifi_req *req)
{
    sniffer_recv_handler cb = req->in;

    return BWIFI_HAL_API_CALL(sniffer_recv_cb_set, cb);
}

static int bwifi_mgmt_sniffer_cmd(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    int cmd = *((int *)in->argv[0]);
    void *param = in->argv[1];

    return BWIFI_HAL_API_CALL(sniffer_cmd, cmd, param);
}

/**
 * bwifi_mgmt_sniffer - sniffer related commands
 *
 * @req: sniffer command
 */
static int bwifi_mgmt_sniffer(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_SNIFFER_SET_RECV_CB:
        ret = bwifi_mgmt_set_sniffer_recv_cb(req);
        break;
    case BWIFI_REQ_SNIFFER_CMD:
        ret = bwifi_mgmt_sniffer_cmd(req);
        break;

    default:
        break;
    }

    return ret;
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_CSI_CAP_REQ
 *******************************************************************************/

#ifdef CSI_REPORT
static int bwifi_mgmt_csi_cap_req(struct bwifi_req *req)
{
    return BWIFI_HAL_API_CALL(csi_cap_req, req->in);
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_STR_CMD
 *******************************************************************************/

static int bwifi_mgmt_str_cmd(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    char *cmd_buf = in->argv[1];
    char *rsp_buf = in->argv[2];
    size_t rsp_size = *((size_t *)in->argv[3]);

    return BWIFI_HAL_API_CALL(str_cmd, iftype, cmd_buf, rsp_buf, rsp_size);
}

/********************************************************************************
 * ID: BWIFI_REQ_DAT_CMD
 *******************************************************************************/

static int bwifi_mgmt_dat_cmd(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t *data_buf = in->argv[1];
    size_t buf_len = *((size_t *)in->argv[2]);

    return BWIFI_HAL_API_CALL(dat_cmd, iftype, data_buf, buf_len);
}

#ifndef WIFI_LOW_LATENCY
/********************************************************************************
 * ID: BWIFI_REQ_TRIGGER_SEND
 *******************************************************************************/

static int bwifi_mgmt_trigger_send(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    const uint8_t *data = in->argv[0];
    int data_len = *((int *)in->argv[1]);
    int info_oft = *((int *)in->argv[2]);

    return BWIFI_HAL_API_CALL(trigger_send, WIFI_IF_SOFTAP, (uint32_t)data, data_len, info_oft);
}

/********************************************************************************
 * ID: BWIFI_REQ_BURST_TX_SEND
 *******************************************************************************/

static int bwifi_mgmt_burst_tx_send(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    struct qlist *list = in->argv[0];
    uint64_t timestamp = *((uint64_t *)in->argv[1]);

    return BWIFI_HAL_API_CALL(burst_tx_send, list, timestamp);
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_IP
 *******************************************************************************/

#if !LWIP_SUPPORT
static int bwifi_mgmt_set_ip_addr(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct ip_info *ip = in->argv[1];

    if (STA_CHECK_INTF(iftype)) {
        if (BWIFI_STATUS(sta, iftype) < BWIFI_STATUS_CONNECTED)
            return BWIFI_R_STATUS_ERROR;

        if (iftype == WIFI_IF_STATION)
            memcpy(&BWIFI_CUR_IP(sta, iftype), ip, sizeof(struct ip_info));
    } else if (iftype == WIFI_IF_SOFTAP) {
        if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF)
            return BWIFI_R_STATUS_ERROR;
#ifdef __P2P_MODE_SUPPORT__
    } else if (iftype == WIFI_IF_P2P) {
        if (BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_CONNECTED)
            return BWIFI_R_STATUS_ERROR;
#endif
    } else {
        return BWIFI_R_STATUS_ERROR;
    }

    TRACE(0, "set ip: %s\n", TR_IPV4(ip->ip));
    TRACE(0, "set mask: %s\n", TR_IPV4(ip->netmask));
    TRACE(0, "set gw: %s\n", TR_IPV4(ip->gw));

    return _bwifi_mgmt_set_ifa_addr(iftype, &ip->ip);
}
#endif

/**
 * bwifi_mgmt_ip_cmd - IP related commands
 *
 * @req: IP command
 */
static int bwifi_mgmt_ip_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    case BWIFI_REQ_IP_SET_STATIC_IP:
        ret = bwifi_mgmt_set_static_ip(req);
        break;
    case BWIFI_REQ_IP_GET_CUR_IP:
        ret = bwifi_mgmt_get_current_ip(req);
        break;
#if defined(__AP_MODE__) || defined(__P2P_MODE_SUPPORT__)
    case BWIFI_REQ_IP_SET_DHCPD_LAN_CFG:
        ret = bwifi_mgmt_set_dhcpd_lan_config(req);
        break;
    case BWIFI_REQ_IP_GET_CLIENT_IP:
        ret = bwifi_mgmt_get_client_ip(req);
        break;
#endif
#if LWIP_DHCP && LWIP_AUTOIP
    case BWIFI_REQ_IP_AUTOIP_EN:
        ret = bwifi_mgmt_autoip_enable(req);
        break;
    case BWIFI_REQ_IP_USE_AUTOIP:
        ret = bwifi_mgmt_use_autoip(req);
        break;
#endif
#endif
    case BWIFI_REQ_IP_GET_NETIF:
        ret = bwifi_mgmt_lwip_get_netif(req);
        break;
    case BWIFI_REQ_IP_NET_LINK_STATUS_CHG:
        ret = bwifi_mgmt_net_link_status_change_req(req);
        break;
    case BWIFI_REQ_IP_INTF_STATUS_CHG:
        ret = bwifi_mgmt_net_intf_status_change(req);
        break;
#endif
#if !LWIP_SUPPORT
    case BWIFI_REQ_IP_SET_IP_ADDR:
        ret = bwifi_mgmt_set_ip_addr(req);
        break;
#endif

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_STA_AUX
 *******************************************************************************/

#ifdef __STA_AUX_SUPPORT__
static int bwifi_mgmt_sta_aux_open(struct bwifi_req *req)
{
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    if (bwifi_mgmt_dhcp_timer_init(WIFI_IF_STA_AUX) != BWIFI_R_OK)
        return BWIFI_R_MEMORY_ERROR;
#endif
#endif
    bwifi_mgmt_lwip_netif_init(WIFI_IF_STA_AUX);
#if LWIP_SUPPORT
    bwifi_mgmt_net_link_status_change(WIFI_IF_STA_AUX, LINK_DOWN);
#endif
#endif

    return BWIFI_HAL_API_CALL(add_if, WIFI_IF_STA_AUX);
}

static int bwifi_mgmt_sta_aux_close(struct bwifi_req *req)
{
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    bwifi_mgmt_dhcp_stop(WIFI_IF_STA_AUX);
    bwifi_mgmt_dhcp_timer_deinit(WIFI_IF_STA_AUX);

#endif
#endif
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_STA_AUX);
#endif

    return BWIFI_HAL_API_CALL(del_if, WIFI_IF_STA_AUX);
}

/**
 * bwifi_mgmt_sta_aux_cmd - sta aux related commands
 *
 * @req: Sta aux command
 */
static int bwifi_mgmt_sta_aux_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_STA_AUX_OPEN:
        ret = bwifi_mgmt_sta_aux_open(req);
        break;
    case BWIFI_REQ_STA_AUX_CLOSE:
        ret = bwifi_mgmt_sta_aux_close(req);
        break;

    default:
        break;
    }

    return ret;
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_AWARE
 *******************************************************************************/

#ifdef __AWARE_MODE_SUPPORT__

static struct bwifi_nan_event_cb bwifi_aware_event_cb;
#define BWIFI_NAN_STORAGE_PATH            ("nan_storage")
#define BWIFI_NAN_STORAGE_IMAGE_MAX_SIZE  (1024)

static struct bwifi_nan_storage_ops bwifi_nan_storage_ops_store;
static struct bwifi_nan_storage_ops *bwifi_nan_storage_ops = NULL;
static uint8_t bwifi_nan_storage_image[BWIFI_NAN_STORAGE_IMAGE_MAX_SIZE];

static int bwifi_nan_storage_ops_load(uint8_t *image, uint32_t len, uint32_t *out_len)
{
    void *handle = NULL;
    uint32_t size = 0;
    uint32_t rd = 0;

    if (!bwifi_nan_storage_ops || !image || !len || !out_len) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }
    *out_len = 0;
    if (!bwifi_nan_storage_ops->open || !bwifi_nan_storage_ops->close ||
        !bwifi_nan_storage_ops->read || !bwifi_nan_storage_ops->write ||
        !bwifi_nan_storage_ops->flush) {
        TRACE(0, "%s storage ops not registered", __func__);
        return -1;
    }

    if (bwifi_nan_storage_ops->open(BWIFI_NAN_STORAGE_PATH, &handle, &size)) {
        TRACE(0, "%s open error", __func__);
        return -1;
    }
    if (size == 0) {
#if 0
        /* new/empty storage: report zero length, keep the image untouched */
        bwifi_nan_storage_ops->close(handle);
        return 0;
#else
        /* new/empty storage: create the image */
        uint32_t wr = 0;
        memset(image, 0, len);
        if (bwifi_nan_storage_ops->write(handle, image, len, &wr)) {
            TRACE(0, "%s write error", __func__);
            bwifi_nan_storage_ops->close(handle);
            return -1;
        }
        if (bwifi_nan_storage_ops->flush(handle)) {
            TRACE(0, "%s flush error", __func__);
            bwifi_nan_storage_ops->close(handle);
            return -1;
        }
        size = wr;
#endif
    }
    if (size > len) {
        TRACE(0, "%s file size %u exceeds image %u", __func__, size, len);
        bwifi_nan_storage_ops->close(handle);
        return -1;
    }

    memset(image, 0, len);
    if (bwifi_nan_storage_ops->read(handle, image, size, &rd)) {
        TRACE(0, "%s read error", __func__);
        bwifi_nan_storage_ops->close(handle);
        return -1;
    }
    *out_len = rd;
    bwifi_nan_storage_ops->close(handle);
    return 0;
}

static int bwifi_nan_storage_ops_save(uint8_t *image, uint32_t len)
{
    void *handle = NULL;
    uint32_t size = 0;
    uint32_t wr = 0;

    if (!bwifi_nan_storage_ops || !image || !len) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }
    if (!bwifi_nan_storage_ops->open || !bwifi_nan_storage_ops->write ||
        !bwifi_nan_storage_ops->flush || !bwifi_nan_storage_ops->close) {
        TRACE(0, "%s storage ops not registered", __func__);
        return -1;
    }

    if (bwifi_nan_storage_ops->open(BWIFI_NAN_STORAGE_PATH, &handle, &size)) {
        TRACE(0, "%s open error", __func__);
        return -1;
    }

    if (bwifi_nan_storage_ops->write(handle, image, len, &wr)) {
        TRACE(0, "%s write error", __func__);
        bwifi_nan_storage_ops->close(handle);
        return -1;
    }
    if (wr != len) {
        TRACE(0, "%s write %u not full %u error", __func__, wr, len);
        bwifi_nan_storage_ops->close(handle);
        return -1;
    }

    if (bwifi_nan_storage_ops->flush(handle)) {
        TRACE(0, "%s flush error", __func__);
        bwifi_nan_storage_ops->close(handle);
        return -1;
    }

    bwifi_nan_storage_ops->close(handle);
    return 0;
}

int bwifi_aware_event_process(BWIFI_EVENT_NAN_T *nan_event)
{
    if (!nan_event) {
        TRACE(0, "%s nan_event NULL error", __func__);
        return -1;
    }

    BWIFI_NAN_EVENT_ID evt_id = nan_event->nan_evt_id;
    BWIFI_NAN_EVENT_INFO_U *evt_info = &nan_event->nan_evt_info;

    switch (evt_id) {
        case EVENT_NAN_SRV_DISC_RESULT:
            if (bwifi_aware_event_cb.nan_event_srv_disc_result) {
                bwifi_aware_event_cb.nan_event_srv_disc_result(&evt_info->srv_disc_result);
            }
            break;
        case EVENT_NAN_SRV_REPLIED:
            if (bwifi_aware_event_cb.nan_event_srv_replied) {
                bwifi_aware_event_cb.nan_event_srv_replied(&evt_info->srv_reply);
            }
            break;
        case EVENT_NAN_SRV_PUB_TERMINATED:
            if (bwifi_aware_event_cb.nan_event_publish_termination) {
                bwifi_aware_event_cb.nan_event_publish_termination(&evt_info->pub_term);
            }
            break;
        case EVENT_NAN_SRV_SUB_TERMINATED:
            if (bwifi_aware_event_cb.nan_event_subscribe_termination) {
                bwifi_aware_event_cb.nan_event_subscribe_termination(&evt_info->sub_term);
            }
            break;
        case EVENT_NAN_SRV_RECEIVE:
            if (bwifi_aware_event_cb.nan_event_received) {
                bwifi_aware_event_cb.nan_event_received(&evt_info->srv_recv);
            }
            break;
        case EVENT_NAN_BOOTSTRAPPING_INDICATION:
            if (bwifi_aware_event_cb.nan_event_bootstrapping_indication) {
                bwifi_aware_event_cb.nan_event_bootstrapping_indication(&evt_info->bp_ind);
            }
            break;
        case EVENT_NAN_BOOTSTRAPPING_CONFIRM:
            if (bwifi_aware_event_cb.nan_event_bootstrapping_confirm) {
                bwifi_aware_event_cb.nan_event_bootstrapping_confirm(&evt_info->bp_cfm);
            }
            break;
        case EVENT_NAN_PAIRING_INDICATION:
            if (bwifi_aware_event_cb.nan_event_pairing_indication) {
                bwifi_aware_event_cb.nan_event_pairing_indication(&evt_info->pairing_ind);
            }
            break;
        case EVENT_NAN_PAIRING_CONFIRM:
            if (bwifi_aware_event_cb.nan_event_pairing_confirm) {
                bwifi_aware_event_cb.nan_event_pairing_confirm(&evt_info->pairing_cfm);
            }
            break;
        case EVENT_NAN_DATAPATH_INDICATION:
            if (bwifi_aware_event_cb.nan_event_datapath_indication) {
                bwifi_aware_event_cb.nan_event_datapath_indication(&evt_info->datapath_ind);
            }
            break;
        case EVENT_NAN_DATAPATH_CONFIRM:
            if (bwifi_aware_event_cb.nan_event_datapath_confirm) {
                bwifi_aware_event_cb.nan_event_datapath_confirm(&evt_info->datapath_cfm);
            }
            break;
        case EVENT_NAN_DATAPATH_TERMINATION:
            if (bwifi_aware_event_cb.nan_event_datapath_termination) {
                bwifi_aware_event_cb.nan_event_datapath_termination(&evt_info->datapath_term);
            }
            break;
        case EVENT_NAN_STORAGE_READ:
        {
            uint32_t image_len = 0;
            if (bwifi_nan_storage_ops_load(bwifi_nan_storage_image,
                sizeof(bwifi_nan_storage_image), &image_len) == 0) {
                if (BWIFI_HAL_API_CALL(nan_storage_init, image_len)) {
                    TRACE(0, "%s nan_storage_init error", __func__);
                } else {
                    BWIFI_HAL_API_CALL(nan_storage_set, bwifi_nan_storage_image, image_len);
                }
            }
        }
            break;
        case EVENT_NAN_STORAGE_WRITE:
        {
            uint32_t image_len = sizeof(bwifi_nan_storage_image);
            if (BWIFI_HAL_API_CALL(nan_storage_get, bwifi_nan_storage_image,
                &image_len) == 0 && image_len > 0) {
                bwifi_nan_storage_ops_save(bwifi_nan_storage_image, image_len);
            }
        }
            break;
        default:
            break;
    }
    return 0;
}

static int bwifi_mgmt_aware_init_req(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    if (!in) {
        TRACE(0, "%s in NULL error", __func__);
        return -1;
    }

    struct bwifi_nan_event_cb *cb = in->argv[0];
    struct bwifi_nan_storage_ops *ops = in->argv[1];
    uint32_t image_len = sizeof(bwifi_nan_storage_image);

    if (!cb) {
        TRACE(0, "nan cb NULL error");
        return -1;
    }

    if (!ops) {
        TRACE(0, "%s ops NULL error", __func__);
        return -1;
    }

    if (BWIFI_HAL_API_CALL(nan_add_vif)) {
        TRACE(0, "nan_add_vif error");
        return -1;
    }

#if LWIP_ETHERNETIF
    bwifi_mgmt_lwip_netif_init(WIFI_IF_SOFTAP);
#endif

    memcpy(&bwifi_aware_event_cb, cb, sizeof(struct bwifi_nan_event_cb));

    memcpy(&bwifi_nan_storage_ops_store, ops, sizeof(struct bwifi_nan_storage_ops));
    bwifi_nan_storage_ops = &bwifi_nan_storage_ops_store;

    if (bwifi_nan_storage_ops_load(bwifi_nan_storage_image,
        sizeof(bwifi_nan_storage_image), &image_len) != 0) {
        TRACE(0, "%s storage load error", __func__);
        goto storage_init_error;
    }
    if (image_len > 0) {
        if (BWIFI_HAL_API_CALL(nan_storage_init, image_len)) {
            TRACE(0, "%s nan_storage_init error", __func__);
            goto storage_init_error;
        }

        if (BWIFI_HAL_API_CALL(nan_storage_set, bwifi_nan_storage_image, image_len)) {
            TRACE(0, "%s nan_storage_set error", __func__);
            goto storage_set_error;
        }
    }
    return 0;

storage_set_error:
    BWIFI_HAL_API_CALL(nan_storage_deinit);
storage_init_error:
#if LWIP_ETHERNETIF
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_SOFTAP);
#endif
    BWIFI_HAL_API_CALL(nan_del_vif);
    memset(&bwifi_aware_event_cb, 0, sizeof(struct bwifi_nan_event_cb));
    memset(&bwifi_nan_storage_ops_store, 0, sizeof(struct bwifi_nan_storage_ops));
    bwifi_nan_storage_ops = NULL;
    memset(bwifi_nan_storage_image, 0, sizeof(bwifi_nan_storage_image));
    return -1;
}

static int bwifi_mgmt_aware_deinit_req(struct bwifi_req *req)
{
#if LWIP_ETHERNETIF
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_SOFTAP);
#endif

    if (BWIFI_HAL_API_CALL(nan_storage_deinit)) {
        TRACE(0, "nan_storage_deinit error");
    }

    if (BWIFI_HAL_API_CALL(nan_del_vif)) {
        TRACE(0, "nan_del_vif error");
    }

    memset(&bwifi_aware_event_cb, 0, sizeof(struct bwifi_nan_event_cb));
    memset(&bwifi_nan_storage_ops_store, 0, sizeof(struct bwifi_nan_storage_ops));
    bwifi_nan_storage_ops = NULL;
    memset(bwifi_nan_storage_image, 0, sizeof(bwifi_nan_storage_image));
    return 0;
}

static int bwifi_mgmt_aware_get_paired_dev_count_req(struct bwifi_req *req)
{
    uint32_t *count = req->in;

    if (BWIFI_HAL_API_CALL(nan_get_paired_dev_count, count)) {
        TRACE(0, "nan_get_paired_dev_count error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_delete_all_paired_dev_req(struct bwifi_req *req)
{
    if (BWIFI_HAL_API_CALL(nan_delete_all_paired_dev)) {
        TRACE(0, "nan_delete_all_paired_dev error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_set_cluster_config_req(struct bwifi_req *req)
{
    struct bwifi_nan_cluster_cfg *cfg = req->in;

    if (!cfg) {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }
    TRACE(0, "%s not implemented", __func__);
    return -1;
}

static int bwifi_mgmt_aware_set_schedule_config_req(struct bwifi_req *req)
{
    struct bwifi_nan_schedule_cfg *cfg = req->in;

    if (!cfg) {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }
    TRACE(0, "%s not implemented", __func__);
    return -1;
}

static int bwifi_mgmt_aware_enable_req(struct bwifi_req *req)
{
    if (BWIFI_HAL_API_CALL(nan_start)) {
        TRACE(0, "nan_start error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_disable_req(struct bwifi_req *req)
{
    if (BWIFI_HAL_API_CALL(nan_stop)) {
        TRACE(0, "nan_stop error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_publish_req(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    struct bwifi_nan_publish_cfg *cfg = in->argv[0];
    int *publish_id = in->argv[1];

    if (BWIFI_HAL_API_CALL(nan_publish, cfg, publish_id)) {
        TRACE(0, "nan_publish error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_publish_cancel_req(struct bwifi_req *req)
{
    int publish_id = *((int *)req->in);

    if (BWIFI_HAL_API_CALL(nan_publish_cancel, publish_id)) {
        TRACE(0, "nan_publish_cancel error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_subscribe_req(struct bwifi_req *req)
{
    struct bwifi_args *args = req->in;
    struct bwifi_nan_subscribe_cfg *cfg = args->argv[0];
    int *subscribe_id = args->argv[1];

    if (BWIFI_HAL_API_CALL(nan_subscribe, cfg, subscribe_id)) {
        TRACE(0, "nan_subscribe error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_subscribe_cancel_req(struct bwifi_req *req)
{
    int subscribe_id = *((int *)req->in);

    if (BWIFI_HAL_API_CALL(nan_subscribe_cancel, subscribe_id)) {
        TRACE(0, "nan_subscribe_cancel error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_transmit_req(struct bwifi_req *req)
{
    TRACE(0, "%s not implemented", __func__);
    return -1;
}

static int bwifi_mgmt_aware_update_publish_req(struct bwifi_req *req)
{
    TRACE(0, "%s not implemented", __func__);
    return -1;
}

static int bwifi_mgmt_aware_bootstrapping_req_req(struct bwifi_req *req)
{
    struct bwifi_args *args = req->in;
    struct bwifi_nan_bootstrapping_req_cfg *cfg = args->argv[0];
    int *bp_ins_id = args->argv[1];

    if (BWIFI_HAL_API_CALL(nan_bootstrapping_req, cfg, bp_ins_id)) {
        TRACE(0, "nan_bootstrapping_req error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_bootstrapping_resp_req(struct bwifi_req *req)
{
    struct bwifi_nan_bootstrapping_resp_cfg *cfg = req->in;

    if (BWIFI_HAL_API_CALL(nan_bootstrapping_resp, cfg)) {
        TRACE(0, "nan_bootstrapping_resp error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_pairing_req_req(struct bwifi_req *req)
{
    struct bwifi_args *args = req->in;
    struct bwifi_nan_pairing_req_cfg *cfg = args->argv[0];
    int *pairing_ins_id = args->argv[1];

    if (!cfg) {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }
    if (cfg->type != BWIFI_NAN_PAIRING_SETUP && cfg->type != BWIFI_NAN_PAIRING_VERIFICATION) {
        TRACE(0, "%s type %d error", __func__, cfg->type);
        return -1;
    }

    if (BWIFI_HAL_API_CALL(nan_pairing_req, cfg, pairing_ins_id)) {
        TRACE(0, "nan_pairing_req error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_pairing_resp_req(struct bwifi_req *req)
{
    struct bwifi_nan_pairing_resp_cfg *cfg = req->in;

    if (!cfg) {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }
    if (cfg->type != BWIFI_NAN_PAIRING_SETUP && cfg->type != BWIFI_NAN_PAIRING_VERIFICATION) {
        TRACE(0, "%s type %d error", __func__, cfg->type);
        return -1;
    }

    if (BWIFI_HAL_API_CALL(nan_pairing_resp, cfg)) {
        TRACE(0, "nan_pairing_resp error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_datapath_req_req(struct bwifi_req *req)
{
    struct bwifi_args *args = req->in;
    struct bwifi_nan_datapath_req_cfg *cfg = args->argv[0];
    int *ndp_ins_id = args->argv[1];

    if (BWIFI_HAL_API_CALL(nan_datapath_req, cfg, ndp_ins_id)) {
        TRACE(0, "nan_datapath_req error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_datapath_resp_req(struct bwifi_req *req)
{
    struct bwifi_nan_datapath_resp_cfg *cfg = req->in;

    if (BWIFI_HAL_API_CALL(nan_datapath_resp, cfg)) {
        TRACE(0, "nan_datapath_resp error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_datapath_end_req(struct bwifi_req *req)
{
    struct bwifi_nan_datapath_end_cfg *cfg = req->in;

    if (BWIFI_HAL_API_CALL(nan_datapath_end, cfg)) {
        TRACE(0, "nan_datapath_end error");
        return -1;
    }
    return 0;
}

static int bwifi_mgmt_aware_cmd(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
        case BWIFI_REQ_AWARE_INIT:
            ret = bwifi_mgmt_aware_init_req(req);
            break;
        case BWIFI_REQ_AWARE_DEINIT:
            ret = bwifi_mgmt_aware_deinit_req(req);
            break;
        case BWIFI_REQ_AWARE_GET_PAIRED_DEV_COUNT:
            ret = bwifi_mgmt_aware_get_paired_dev_count_req(req);
            break;
        case BWIFI_REQ_AWARE_DELETE_ALL_PAIRED_DEV:
            ret = bwifi_mgmt_aware_delete_all_paired_dev_req(req);
            break;
        case BWIFI_REQ_AWARE_SET_CLUSTER_CONFIG:
            ret = bwifi_mgmt_aware_set_cluster_config_req(req);
            break;
        case BWIFI_REQ_AWARE_SET_SCHEDULE_CONFIG:
            ret = bwifi_mgmt_aware_set_schedule_config_req(req);
            break;
        case BWIFI_REQ_AWARE_ENABLE:
            ret = bwifi_mgmt_aware_enable_req(req);
            break;
        case BWIFI_REQ_AWARE_DISABLE:
            ret = bwifi_mgmt_aware_disable_req(req);
            break;
        case BWIFI_REQ_AWARE_PUBLISH:
            ret = bwifi_mgmt_aware_publish_req(req);
            break;
        case BWIFI_REQ_AWARE_PUBLISH_CANCEL:
            ret = bwifi_mgmt_aware_publish_cancel_req(req);
            break;
        case BWIFI_REQ_AWARE_SUBSCRIBE:
            ret = bwifi_mgmt_aware_subscribe_req(req);
            break;
        case BWIFI_REQ_AWARE_SUBSCRIBE_CANCEL:
            ret = bwifi_mgmt_aware_subscribe_cancel_req(req);
            break;
        case BWIFI_REQ_AWARE_TRANSMIT:
            ret = bwifi_mgmt_aware_transmit_req(req);
            break;
        case BWIFI_REQ_AWARE_UPDATE_PUBLISH:
            ret = bwifi_mgmt_aware_update_publish_req(req);
            break;
        case BWIFI_REQ_AWARE_BOOTSTRAPPING_REQ:
            ret = bwifi_mgmt_aware_bootstrapping_req_req(req);
            break;
        case BWIFI_REQ_AWARE_BOOTSTRAPPING_RESP:
            ret = bwifi_mgmt_aware_bootstrapping_resp_req(req);
            break;
        case BWIFI_REQ_AWARE_PAIRING_REQ:
            ret = bwifi_mgmt_aware_pairing_req_req(req);
            break;
        case BWIFI_REQ_AWARE_PAIRING_RESP:
            ret = bwifi_mgmt_aware_pairing_resp_req(req);
            break;
        case BWIFI_REQ_AWARE_DATAPATH_REQ:
            ret = bwifi_mgmt_aware_datapath_req_req(req);
            break;
        case BWIFI_REQ_AWARE_DATAPATH_RESP:
            ret = bwifi_mgmt_aware_datapath_resp_req(req);
            break;
        case BWIFI_REQ_AWARE_DATAPATH_END:
            ret = bwifi_mgmt_aware_datapath_end_req(req);
            break;
        default:
            break;
    }

    return ret;
}
#endif

/********************************************************************************
 * ID: BWIFI_REQ_NONBLOCK_AND_FREE
 *******************************************************************************/

static bool _bwifi_mgmt_event_connecting(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_CONNECTING)
        return false;

    BWIFI_CONN_STATE(sta, iftype) = event->event_info.connecting.state;

    TRACE(0, "%swifi connecting state: %s\n",
          BWIFI_STA_STR(iftype), interstate2str[BWIFI_CONN_STATE(sta, iftype)]);

    return true;
}

static bool _bwifi_mgmt_event_connected(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_CONNECTING)
        return false;

    TRACE(0, "%swifi connected to %s, " TR_MACSTR ", ch:%d\n",
          BWIFI_STA_STR(iftype),
          TR_SSID(event->event_info.connected.ssid,
          event->event_info.connected.ssid_len),
          TR_MAC2STR(event->event_info.connected.bssid),
          event->event_info.connected.channel);

    bwifi_mgmt_change_status(iftype, BWIFI_STATUS_CONNECTED);

#if LWIP_SUPPORT
    bwifi_mgmt_net_link_status_change(iftype, LINK_UP);
#endif

    _bwifi_mgmt_set_current_channel(iftype, event->event_info.connected.channel);

#ifdef WIFI_FLUSH_SCAN_RES_ON_CONNECTED
    BWIFI_HAL_API_CALL(flush_scan_result, iftype);
#endif

    return true;
}

static bool _bwifi_mgmt_event_disconnected(struct bwifi_event *event)
{
    bool ret = false;
    BWIFI_STATUS_T last_status;
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    last_status = BWIFI_STATUS(sta, iftype);

    if (last_status == BWIFI_STATUS_IDLE || last_status == BWIFI_STATUS_SCANNING) {
        /*
         * DISCONNECTED event reported when supplicant state switch from
         * SCANNING to DISCONNECTED, if this is triggered by a manual scan
         * (bwifi_scan/config_scan) before connecting, just ignore it.
         */
        return false;
    }

#if LWIP_SUPPORT
    if (last_status >= BWIFI_STATUS_CONNECTED)
        bwifi_mgmt_net_link_status_change(iftype, LINK_DOWN);
#endif

    if (last_status == BWIFI_STATUS_DISCONNECTING ||
        last_status >= BWIFI_STATUS_CONNECTED) {
        TRACE(0, "%swifi disconnected from AP, reason:%04x\n",
              BWIFI_STA_STR(iftype), event->event_info.disconnected.reason);
        ret = true;
    }

    if (last_status == BWIFI_STATUS_ONLINE_SCANNING)
        BWIFI_HAL_API_CALL(abort_scan, iftype);

    /* Clear working channel */
    _bwifi_mgmt_set_current_channel(iftype, 0);

    /* Clear low power configuration */
    if (iftype == WIFI_IF_STATION)
        _bwifi_mgmt_low_power_config(false);

    bwifi_mgmt_change_status(iftype, BWIFI_STATUS_IDLE);
    BWIFI_CONN_STATE(sta, iftype) = INTER_STATE_INVALID;

    return ret;
}

static bool _bwifi_mgmt_event_got_ip(struct bwifi_event *event)
{
    struct ip_info *current_ip;
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    current_ip = &BWIFI_CUR_IP(sta, iftype);

    if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_DHCPING ||
        BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_CONNECTED ||
        BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP) {

#if LWIP_DHCP
        if (!bwifi_mgmt_use_static_ip(iftype))
            bwifi_mgmt_dhcp_timer_stop(iftype);
#endif

        current_ip->ip = event->event_info.got_ip.ip;
        current_ip->netmask = event->event_info.got_ip.mask;
        current_ip->gw = event->event_info.got_ip.gw;

        TRACE(0, "get ip:%s\n", TR_IPV4(current_ip->ip));
        TRACE(0, "get mask:%s\n", TR_IPV4(current_ip->netmask));
        TRACE(0, "get gw:%s\n", TR_IPV4(current_ip->gw));

        _bwifi_mgmt_set_ifa_addr(iftype, (uint32_t *)&current_ip->ip);

        return true;
    }

    return false;
}

static bool _bwifi_mgmt_event_dhcp_timeout(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

#if LWIP_AUTOIP
    if (bwifi_mgr.intf[iftype].lwip.autoip_enable) {
        TRACE(0, "lwip start autoip...\n");
        return false;
    }
#endif

    if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_DHCPING)
        BWIFI_HAL_API_CALL(disconnect, iftype);

    return false;
}

static bool _bwifi_mgmt_event_wps_connected(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    if (iftype != WIFI_IF_STATION)
        return false;

    if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_WPS_CONNECTING)
        return false;

    TRACE(0, "%sWPS connected to %s success\n", BWIFI_STA_STR(iftype),
          TR_SSID(event->event_info.connected.ssid, event->event_info.connected.ssid_len));

    return true;
}

static bool _bwifi_mgmt_event_roam_complete(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id);

    TRACE(0, "%swifi roamed to %s, " TR_MACSTR ", ch:%d, renew_dhcp:%d\n",
          BWIFI_STA_STR(iftype),
          TR_SSID(event->event_info.roam_complete.ssid,
          event->event_info.roam_complete.ssid_len),
          TR_MAC2STR(event->event_info.roam_complete.bssid),
                     event->event_info.roam_complete.channel,
                     event->event_info.roam_complete.renew_dhcp);

#if LWIP_SUPPORT
#if LWIP_DHCP
    if (!bwifi_mgmt_use_static_ip(iftype)) {
        if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_DHCPING) {
            bwifi_mgmt_dhcp_stop(iftype);
            bwifi_mgmt_dhcp_start(iftype, 30 * 1000);
        } else if (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP) {
            if (event->event_info.roam_complete.renew_dhcp) {
                if (iftype == WIFI_IF_STATION)
                    _bwifi_mgmt_low_power_config(false);
                bwifi_mgmt_dhcp_start(iftype, 30 * 1000);
                bwifi_mgmt_change_status(iftype, BWIFI_STATUS_DHCPING);
            }
        }
    }
#endif
#endif

    /* Associated frequency changed */
    if (BWIFI_CUR_CHAN(sta, iftype) != event->event_info.roam_complete.channel)
        _bwifi_mgmt_set_current_channel(iftype, event->event_info.roam_complete.channel);

    return true;
}

#ifdef __AP_MODE__
static bool _bwifi_mgmt_event_ap_started(struct bwifi_event *event)
{
    TRACE(0, "AP started on ch%d\n", event->event_info.ap_started.channel);

    BWIFI_STATUS(ap, WIFI_IF_SOFTAP) = BWIFI_SOFTAP_STATUS_ON;

#ifdef __WIFI_PM_EXTEND__
    /* Set config PS when AP started */
    bwifi_mgmt_set_ps_cfg(WIFI_IF_SOFTAP, BWIFI_PS_CFG(WIFI_IF_SOFTAP));
    /* No need to hold high cpu freq on PM extend mode */
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
#endif
    /* AP started event needs to configure DPD */
    BWIFI_HAL_API_CALL(work_channel_notify, WIFI_IF_SOFTAP, event->event_info.ap_started.channel);

    return true;
}

static bool _bwifi_mgmt_event_ap_stopped(struct bwifi_event *event)
{
    TRACE(0, "AP stopped\n");

    /* Start AP fail, to close some configuration enabled when starting */
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF) {
        _bwifi_mgmt_softap_stop();
    } else {
        BWIFI_STATUS(ap, WIFI_IF_SOFTAP) = BWIFI_SOFTAP_STATUS_OFF;
#ifdef __WIFI_PM_EXTEND__
        /* Enable power save */
        bwifi_mgmt_set_ps_cfg(WIFI_IF_SOFTAP, 1);
#endif
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    return true;
}

static bool _bwifi_mgmt_event_ap_sta_connected(struct bwifi_event *event)
{
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON)
        return false;

    TRACE(0, "STA " TR_MACSTR " connected\n",
          TR_MAC2STR(event->event_info.sta_connected.mac));

    return true;
}

static bool _bwifi_mgmt_event_ap_sta_disconnected(struct bwifi_event *event)
{
    if (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) != BWIFI_SOFTAP_STATUS_ON)
        return false;

    TRACE(0, "STA " TR_MACSTR " disconnected reason=%d\n",
          TR_MAC2STR(event->event_info.sta_disconnected.mac),
          event->event_info.sta_disconnected.reason);

    return true;
}
#endif

static bool _bwifi_mgmt_event_chan_notify(struct bwifi_event *event)
{
    BWIFI_INTF_TYPE_T iftype = event->event_info.notify_channel.if_type;

    TRACE(0, "wifi working channel changed, iftype=%d, new_ch=%d\n",
          iftype, event->event_info.notify_channel.channel);

    if (STA_CHECK_INTF(iftype)) {
        if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_CONNECTED &&
            BWIFI_CUR_CHAN(sta, iftype) != event->event_info.notify_channel.channel) {

            _bwifi_mgmt_set_current_channel(iftype, event->event_info.notify_channel.channel);

            return true;
        }
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (iftype == WIFI_IF_P2P)
        return true;
#endif

    return false;
}

static bool _bwifi_mgmt_event_coex_mode_chg(struct bwifi_event *event)
{
    TRACE(0, "%s coex mode change %d\n",
          COEX_METRICS_PREFIX, event->event_info.coex_mode.mode);

    return true;
}

#ifdef __P2P_MODE_SUPPORT__
static bool _bwifi_mgmt_event_p2pmode_event(struct bwifi_event *event)
{
    BWIFI_EVENT_P2P_T *p2p_event = &event->event_info.p2p_event;

    return bwifi_mgmt_p2p_event_process(p2p_event->p2p_event_id, &p2p_event->p2p_event);
}
#endif

#ifdef __AWARE_MODE_SUPPORT__
static bool _bwifi_mgmt_event_nan_event(struct bwifi_event *event)
{
    /* NAN events are dispatched to the user callbacks in the bottom-half. */
    return true;
}
#endif

static bool _bwifi_mgmt_event_recover(struct bwifi_event *event)
{
    if (bwifi_mgr.terminate) {
        TRACE(0, "During wifi deinit process, abort reset action\n");
        return false;
    }

    return true;
}

static int bwifi_mgmt_handle_event(struct bwifi_req *req)
{
    struct bwifi_bh_event *event_bh = req->in;
    struct bwifi_event *event = &event_bh->event;
    bool rm_evt = false;
    bool need_bh = false;
    BWIFI_SYSTEM_EVENT evt_id = BWIFI_SYSTEM_EVENT_GET(event->event_id);

#ifdef __WIFI_RM_EXTEND__
    rm_evt = evt_id == EVENT_RADIO_MEASURE_NOTIFY;
#endif

#ifdef __STA_AUX_SUPPORT__
    if (BWIFI_SYSTEM_EVENT_CHECK_AUX_FLAG(event->event_id)) {
        TRACE(0, "[WIFI] %sstatus %s, event %d\n", BWIFI_STA_STR(WIFI_IF_STA_AUX),
              status2str[BWIFI_STATUS(sta, WIFI_IF_STA_AUX)], evt_id);
    } else
#endif
    if (!rm_evt) {
        TRACE(0, "[WIFI] %sstatus %s, event %d\n", BWIFI_STA_STR(WIFI_IF_STATION),
              status2str[BWIFI_STATUS(sta, WIFI_IF_STATION)], evt_id);
    }

    /* Set last status */
    for (int i = 0; i < WIFI_IF_MAX; i++)
        event_bh->last_status[i] = -1;

    event_bh->last_status[WIFI_IF_STATION] = BWIFI_STATUS(sta, WIFI_IF_STATION);
    event_bh->last_status[WIFI_IF_SOFTAP] = BWIFI_STATUS(ap, WIFI_IF_SOFTAP);
#ifdef __P2P_MODE_SUPPORT__
    event_bh->last_status[WIFI_IF_P2P] = BWIFI_STATUS(p2p, WIFI_IF_P2P);
#endif
#ifdef __STA_AUX_SUPPORT__
    event_bh->last_status[WIFI_IF_STA_AUX] = BWIFI_STATUS(sta, WIFI_IF_STA_AUX);
#endif

    switch (evt_id) {
    case EVENT_STAMODE_SCAN_DONE:
        need_bh = true;
        break;
#ifdef WIFI_SCHED_SCAN
    case EVENT_STAMODE_SCHED_SCAN_DONE:
        need_bh = true;
        break;
#endif
    case EVENT_STAMODE_CONNECTING:
        need_bh = _bwifi_mgmt_event_connecting(event);
        break;
    case EVENT_STAMODE_CONNECTED:
        need_bh = _bwifi_mgmt_event_connected(event);
        break;
    case EVENT_STAMODE_DISCONNECTED:
        need_bh = _bwifi_mgmt_event_disconnected(event);
        break;
    case EVENT_STAMODE_GOT_IP:
        need_bh = _bwifi_mgmt_event_got_ip(event);
        break;
    case EVENT_STAMODE_DHCP_TIMEOUT:
        need_bh = _bwifi_mgmt_event_dhcp_timeout(event);
        break;
    case EVENT_STAMODE_WPS_CONNECTED:
        need_bh = _bwifi_mgmt_event_wps_connected(event);
        break;
    case EVENT_STAMODE_ROAM_COMPLETE:
        need_bh = _bwifi_mgmt_event_roam_complete(event);
        break;
#ifdef __AP_MODE__
    case EVENT_SAPMODE_AP_STARTED:
        need_bh = _bwifi_mgmt_event_ap_started(event);
        break;
    case EVENT_SAPMODE_AP_STOPPED:
        need_bh = _bwifi_mgmt_event_ap_stopped(event);
        break;
    case EVENT_SAPMODE_STA_CONNECTED:
        need_bh = _bwifi_mgmt_event_ap_sta_connected(event);
        break;
    case EVENT_SAPMODE_STA_DISCONNECTED:
        need_bh = _bwifi_mgmt_event_ap_sta_disconnected(event);
        break;
#endif
    case EVENT_WORK_CHANNEL_NOTIFY:
        need_bh = _bwifi_mgmt_event_chan_notify(event);
        break;
    case EVENT_COEX_MODE_CHANGE:
        need_bh = _bwifi_mgmt_event_coex_mode_chg(event);
        break;
#ifdef __P2P_MODE_SUPPORT__
    case EVENT_P2PMODE_EVENT:
        need_bh = _bwifi_mgmt_event_p2pmode_event(event);
        break;
#endif
    case EVENT_LMAC_FATAL_ERROR:
        need_bh = _bwifi_mgmt_event_recover(event);
        break;
#ifdef __AWARE_MODE_SUPPORT__
    case EVENT_NAN_EVENT:
        need_bh = _bwifi_mgmt_event_nan_event(event);
        break;
#endif
#ifdef __WIFI_RM_EXTEND__
    case EVENT_RADIO_MEASURE_NOTIFY:
        need_bh = true;
        break;
#endif
#ifdef WIFI_WAKEUP_SRC_DIAG
    case EVENT_WAKEUP_SRC_NOTIFY:
        need_bh = true;
        break;
#endif

    default:
        break;
    }

    bwifi_mgmt_process_pending_req(event);

    /* Auxiliary station temporarily does not notify messages to user-space. */
#ifdef __STA_AUX_SUPPORT__
    if (BWIFI_SYSTEM_EVENT_CHECK_AUX_FLAG(event->event_id)) {
        BWIFI_SYSTEM_EVENT_CLR_AUX_FLAG(event->event_id);
        need_bh = false;
    }
#endif

    if (need_bh) {
        if (bwifi_event_bh_send(event_bh)) {
            free(event_bh);
            TRACE(0, "%s, send event fail", __func__);
        }
    } else {
        free(event_bh);
    }

    return BWIFI_R_OK;
}

/**
 * bwifi_mgmt_nonblock_and_free_req - The request is non‑blocking with allocated in parameter.
 *
 * @req: Nonblock and free request
 */
static int bwifi_mgmt_nonblock_and_free_req(struct bwifi_req *req)
{
    int ret = BWIFI_R_INVALID_ARG;

    switch (req->sub_id) {
    case BWIFI_REQ_EVENT:
        ret = bwifi_mgmt_handle_event(req);
        break;

    default:
        break;
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_DEL_PENDING_REQ
 *******************************************************************************/

static int bwifi_mgmt_del_pending_req(struct bwifi_req *req)
{
    struct bwifi_req *del_req = req->in;
    struct bwifi_req *cur, *next;
    int ret = BWIFI_R_COMMON_FAIL;

    dlist_for_each_entry_safe(cur, next, &bwifi_mgr.pending_reqs, struct bwifi_req, list) {
        if (cur == del_req) {
            dlist_del(&del_req->list);
            net_link_del_msg(&bwifi_mgr.link_mgr);
            ret = BWIFI_R_OK;
            break;
        }
    }

    return ret;
}

/********************************************************************************
 * ID: BWIFI_REQ_TERMINATE
 *******************************************************************************/

static int bwifi_mgmt_terminate(struct bwifi_req *req)
{
    /* Stop handling new requests */
    bwifi_mgr.terminate = true;

    return BWIFI_R_OK;
}

static const bwifi_mgmt_req_fn_t bwifi_mgmt_req_fn_tbl[BWIFI_REQ_NUM] = {
    [BWIFI_REQ_WIFI_INIT]             = bwifi_mgmt_wifi_init,
    [BWIFI_REQ_WIFI_DEINIT]           = bwifi_mgmt_wifi_deinit,
    [BWIFI_REQ_GET_STATUS]            = bwifi_mgmt_get_status,
    [BWIFI_REQ_NETWORK]               = bwifi_mgmt_network_cmd,
    [BWIFI_REQ_SCAN]                  = bwifi_mgmt_scan_cmd,
    [BWIFI_REQ_CONN]                  = bwifi_mgmt_conn_cmd,
    [BWIFI_REQ_OP_GET]                = bwifi_mgmt_op_get,
    [BWIFI_REQ_OP_SET]                = bwifi_mgmt_op_set,
    [BWIFI_REQ_SET_CB]                = bwifi_mgmt_set_cb,
#ifdef __AP_MODE__
    [BWIFI_REQ_SOFTAP]                = bwifi_mgmt_softap_cmd,
#endif
    [BWIFI_REQ_SWITCH_CHANNEL]        = bwifi_mgmt_switch_channel,
    [BWIFI_REQ_SEND_MGMT_FRAME]       = bwifi_mgmt_send_mgmt_frame,
    [BWIFI_REQ_PS]                    = bwifi_mgmt_ps,
    [BWIFI_REQ_RESET]                 = bwifi_mgmt_reset,
    [BWIFI_REQ_POWER_ON]              = bwifi_mgmt_power_on,
#ifdef __P2P_MODE_SUPPORT__
    [BWIFI_REQ_P2P]                   = bwifi_mgmt_p2p,
#endif
    [BWIFI_REQ_EXT_VDR_CMD]           = bwifi_mgmt_ext_vendor_cmd_req,
    [BWIFI_REQ_COEX]                  = bwifi_mgmt_coex_cmd,
#ifdef __SNIFFER_MODE__
    [BWIFI_REQ_SNIFFER]               = bwifi_mgmt_sniffer,
#endif
#ifdef CSI_REPORT
    [BWIFI_REQ_CSI_CAP_REQ]           = bwifi_mgmt_csi_cap_req,
#endif
    [BWIFI_REQ_STR_CMD]               = bwifi_mgmt_str_cmd,
    [BWIFI_REQ_DAT_CMD]               = bwifi_mgmt_dat_cmd,
#ifndef WIFI_LOW_LATENCY
    [BWIFI_REQ_TRIGGER_SEND]          = bwifi_mgmt_trigger_send,
    [BWIFI_REQ_BURST_TX_SEND]         = bwifi_mgmt_burst_tx_send,
#endif
    [BWIFI_REQ_IP]                    = bwifi_mgmt_ip_cmd,
#ifdef __STA_AUX_SUPPORT__
    [BWIFI_REQ_STA_AUX]               = bwifi_mgmt_sta_aux_cmd,
#endif
#ifdef __AWARE_MODE_SUPPORT__
    [BWIFI_REQ_AWARE]                 = bwifi_mgmt_aware_cmd,
#endif
    [BWIFI_REQ_NONBLOCK_AND_FREE]     = bwifi_mgmt_nonblock_and_free_req,
    [BWIFI_REQ_DEL_PENDING_REQ]       = bwifi_mgmt_del_pending_req,
    [BWIFI_REQ_TERMINATE]             = bwifi_mgmt_terminate,
};

static void _bwifi_mgmt_req_post(struct bwifi_req *req, int ret)
{
    /* Get error code */
    req->cmd_ret = ret;

    if (!req->wait_evts || ret) {
        osSemaphoreRelease(req->cmd_sem);
        net_link_del_msg(&bwifi_mgr.link_mgr);
        return;
    }

    /* Move the request to pending list for waiting for the event */
    dlist_add_tail(&bwifi_mgr.pending_reqs, &req->list);
}

static void _bwifi_mgmt_nonblock_req_check_and_free(struct bwifi_req *req)
{
    if (req->id == BWIFI_REQ_NONBLOCK_AND_FREE && req->in)
        free(req->in);
}

void bwifi_mgmt_req_handler(struct bwifi_req *req)
{
    if (req->id >= BWIFI_REQ_NUM)
        return;

    if (req->cmd_sem) {
        ASSERT(req->self, "%s request id:%d has invalid self pointer", __func__, req->id);
        req = req->self;
    }

    if (bwifi_mgmt_req_fn_tbl[req->id]) {
        int ret = BWIFI_R_NOT_INITED;

        if (!bwifi_mgr.terminate)
            ret = bwifi_mgmt_req_fn_tbl[req->id](req);
        else
            _bwifi_mgmt_nonblock_req_check_and_free(req);

        /* Block request */
        if (req->cmd_sem)
            _bwifi_mgmt_req_post(req, ret);
        else
            net_link_del_msg(&bwifi_mgr.link_mgr);
    }
}
