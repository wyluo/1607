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
#include "wifi_mac_ind.h"
#include "net_defs.h"

static  evt_recv_handler _evt_notify_cb = NULL;
#ifdef CSI_REPORT
static  csi_recv_handler _rx_csi_cb = NULL;
#endif
static  wifi_mac_alive_handler      _alive_cb = NULL;
static  wifi_mac_rx_data_handler    _rx_data_cb = NULL;
static  wifi_mgmt_recv_handler      _rx_mgmt_cb = NULL;
static  uint16_t                    _rx_mgmt_subscribe = 0;

#ifdef __SNIFFER_MODE__
static  wifi_mac_rx_sniffer_handler _rx_sniffer_cb = NULL;
#endif

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
static  spurious_frame_recv_handler _spurious_frame_recv_cb = NULL;
#endif
static  radar_detected_info_recv_handler _radar_detected_recv_cb = NULL;

#ifdef __WIFI_RM_EXTEND__
static wifi_rm_result_recv_handler _rm_result_recv_cb = NULL;
#endif

static wifi_mac_bcn_q_tx_done_handler _bcn_q_tx_done_cb = NULL;

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
static wifi_tx_data_frame_ack_handler _tx_data_frame_ack_cb = NULL;
#endif

#ifdef WIFI_TX_PKTLOSS_IND
static wifi_tx_pktloss_info_handler _tx_pktloss_info_cb = NULL;
#endif

void wifi_mac_reg_rx_event_handler(evt_recv_handler cb)
{
    _evt_notify_cb = cb;
}

void wifi_mac_unreg_rx_event_handler(void)
{
    _evt_notify_cb = NULL;
}

void wifi_mac_reg_alive_handler(wifi_mac_alive_handler cb)
{
    _alive_cb = cb;
}

void wifi_mac_unreg_alive_handler(void)
{
    _alive_cb = NULL;
}

void wifi_mac_reg_rx_data_handler(wifi_mac_rx_data_handler cb)
{
    _rx_data_cb = cb;
}

void wifi_mac_unreg_rx_data_handler(void)
{
    _rx_data_cb = NULL;
}

void wifi_mac_reg_rx_mgmt_frame_handler(wifi_mgmt_recv_handler cb, uint16_t subscribe_types)
{
    _rx_mgmt_cb = cb;
    _rx_mgmt_subscribe = subscribe_types;
}

void wifi_mac_rx_beacon_frame(uint8_t *ies, int ies_len, struct bwifi_rx_info *rx_info)
{
    if (_rx_mgmt_cb && (_rx_mgmt_subscribe & BIT(WIFI_MGMT_STYPE_BEACON))) {
        _rx_mgmt_cb(ies, ies_len, rx_info);
    }
}

void wifi_mac_rx_mgmt_frame(uint8_t *data, int data_len, uint8_t stype, int8_t rssi, uint16_t freq)
{
    struct wifi_rx_frame_info param_cb = {0};

    if (_rx_mgmt_cb && (_rx_mgmt_subscribe & BIT(stype))) {
        param_cb.signal = rssi;
        param_cb.freq = freq;
        _rx_mgmt_cb(data, data_len, &param_cb);
    }
}

#ifdef CSI_REPORT
void wifi_mac_reg_rx_csi_handler(csi_recv_handler cb)
{
    _rx_csi_cb = cb;
}

void wifi_mac_unreg_rx_csi_handler(void)
{
    _rx_csi_cb = NULL;
}

#endif

#ifdef __SNIFFER_MODE__
void wifi_mac_reg_rx_sniffer_handler(wifi_mac_rx_sniffer_handler cb)
{
    _rx_sniffer_cb = cb;
}
void wifi_mac_unreg_rx_sniffer_handler(void)
{
    _rx_sniffer_cb = NULL;
}
#endif

void wifi_mac_ind_event(BWIFI_SYSTEM_EVENT_T *event)
{
    if (_evt_notify_cb != NULL) {
        _evt_notify_cb(event);
    }
}

#ifdef CSI_REPORT
void wifi_mac_ind_csi(uint8 *data, int len, uint8 stbc)
{
    if (_rx_csi_cb != NULL) {
        _rx_csi_cb((const void *)data, len, stbc);
    }
}
#endif

void wifi_mac_ind_alive(int period, bool low_memory)
{
    if (_alive_cb != NULL) {
        _alive_cb(period, low_memory);
    }
}

int wifi_mac_ind_data(void *skb)
{
    if (_rx_data_cb != NULL) {
        return _rx_data_cb(skb);
    }
    return -1;
}

#ifdef __SNIFFER_MODE__
void wifi_mac_ind_sniffer_pkt(void *skb, uint8 rssi)
{
    if (_rx_sniffer_cb != NULL) {
        _rx_sniffer_cb(skb, rssi);
    }
}
#endif

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
void wifi_mac_reg_spurious_recv_handler(spurious_frame_recv_handler cb)
{
    _spurious_frame_recv_cb = cb;
}

void wifi_mac_ind_spurious_recv(uint8_t *data, int len, struct bwifi_rx_info *rx_info)
{
    if (_spurious_frame_recv_cb != NULL)
        _spurious_frame_recv_cb((void *)data, len, rx_info);
}
#endif

void wifi_mac_reg_radar_detected_recv_handler(radar_detected_info_recv_handler cb)
{
    _radar_detected_recv_cb = cb;
}

int wifi_mac_ind_radar_detected_recv(uint16_t freq)
{
    if (_radar_detected_recv_cb != NULL) {
        // user process the radar event
        _radar_detected_recv_cb(freq);
        return 0;
    }

    return -1;
}

#ifdef __WIFI_RM_EXTEND__
void wifi_mac_reg_rm_result_handler(wifi_rm_result_recv_handler cb)
{
    _rm_result_recv_cb = cb;
}

int wifi_mac_ind_rm_result(void *params)
{
    if (_rm_result_recv_cb != NULL) {
        _rm_result_recv_cb(params);
        return 0;
    }

    return -1;
}
#endif

void wifi_mac_reg_bcn_q_tx_done_handler(wifi_mac_bcn_q_tx_done_handler cb)
{
    _bcn_q_tx_done_cb = cb;
}
void wifi_mac_unreg_bcn_q_tx_done_handler(void)
{
    _bcn_q_tx_done_cb = NULL;
}

void wifi_mac_ind_bcn_q_tx_done(struct bwifi_tx_done_info *params)
{
    if (_bcn_q_tx_done_cb != NULL) {
        _bcn_q_tx_done_cb(params);
    }
}

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
void wifi_mac_reg_tx_data_frame_ack_handler(wifi_tx_data_frame_ack_handler cb)
{
    _tx_data_frame_ack_cb = cb;
}

void wifi_mac_ind_tx_data_frame_ack(void *params)
{
    if (_tx_data_frame_ack_cb != NULL) {
        _tx_data_frame_ack_cb(params);
    }
}
#endif

#ifdef WIFI_TX_PKTLOSS_IND
void wifi_mac_reg_tx_pktloss_handler(wifi_tx_pktloss_info_handler cb)
{
    _tx_pktloss_info_cb = cb;
}

void wifi_mac_ind_tx_pktloss(uint8_t vif_idx, uint8_t *addr, uint32_t tx_cont_fail_pkts)
{
    if (_tx_pktloss_info_cb != NULL) {
        _tx_pktloss_info_cb(vif_idx, addr, tx_cont_fail_pkts);
    }
}
#endif
