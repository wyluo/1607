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

#ifndef __WIFI_MAC_IND_H__
#define __WIFI_MAC_IND_H__

#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

struct wifi_rx_frame_info {
    int8_t signal;
    uint16_t freq;
};

extern struct wifi_init_param wifi_param;
typedef void (*wifi_mac_alive_handler)(int period, bool low_memory);
typedef int (*wifi_mac_rx_data_handler)(void *skb);
#ifdef __SNIFFER_MODE__
typedef void (*wifi_mac_rx_sniffer_handler)(void *skb, uint8_t rssi);
#endif

extern void wifi_mac_reg_rx_event_handler(evt_recv_handler cb);
extern void wifi_mac_unreg_rx_event_handler();
extern void wifi_mac_reg_alive_handler(wifi_mac_alive_handler cb);
extern void wifi_mac_unreg_alive_handler();
extern void wifi_mac_reg_rx_data_handler(wifi_mac_rx_data_handler cb);
extern void wifi_mac_unreg_rx_data_handler();
extern void wifi_mac_reg_rx_mgmt_frame_handler(wifi_mgmt_recv_handler cb, uint16_t subscribe_types);

#ifdef CSI_REPORT
extern void wifi_mac_reg_rx_csi_handler(csi_recv_handler cb);
extern void wifi_mac_unreg_rx_csi_handler();
#endif

#ifdef __SNIFFER_MODE__
extern void wifi_mac_reg_rx_sniffer_handler(wifi_mac_rx_sniffer_handler cb);
extern void wifi_mac_unreg_rx_sniffer_handler();
#endif

extern void wifi_mac_ind_event(BWIFI_SYSTEM_EVENT_T *event);
#ifdef CSI_REPORT
extern void wifi_mac_ind_csi(uint8_t *data, int len, uint8_t stbc);
#endif
extern void wifi_mac_ind_alive(int period, bool low_memory);
extern int wifi_mac_ind_data(void *skb);
#ifdef __SNIFFER_MODE__
extern void wifi_mac_ind_sniffer_pkt(void *skb, uint8_t rssi);
#endif

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
extern void wifi_mac_reg_spurious_recv_handler(spurious_frame_recv_handler cb);
extern void wifi_mac_ind_spurious_recv(uint8_t *data, int len, struct bwifi_rx_info *rx_info);
#endif

extern void wifi_mac_rx_beacon_frame(uint8_t *ies, int ies_len, struct bwifi_rx_info *rx_info);

extern void wifi_mac_rx_mgmt_frame(uint8_t *data, int data_len, uint8_t stype,
                                   int8_t rssi, uint16_t freq);

extern void wifi_mac_reg_radar_detected_recv_handler(radar_detected_info_recv_handler cb);

#ifdef __WIFI_RM_EXTEND__
extern void wifi_mac_reg_rm_result_handler(wifi_rm_result_recv_handler cb);
extern int wifi_mac_ind_rm_result(void *params);
#endif

extern void wifi_mac_reg_bcn_q_tx_done_handler(wifi_mac_bcn_q_tx_done_handler cb);
extern void wifi_mac_unreg_bcn_q_tx_done_handler(void);
extern void wifi_mac_ind_bcn_q_tx_done(struct bwifi_tx_done_info *params);

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
extern void wifi_mac_reg_tx_data_frame_ack_handler(wifi_tx_data_frame_ack_handler cb);
extern void wifi_mac_ind_tx_data_frame_ack(void *params);
#endif

#ifdef WIFI_TX_PKTLOSS_IND
extern void wifi_mac_reg_tx_pktloss_handler(wifi_tx_pktloss_info_handler cb);
extern void wifi_mac_ind_tx_pktloss(uint8_t vif_idx, uint8_t *addr, uint32_t tx_cont_fail_pkts);
#endif

#ifdef __cplusplus
}
#endif

#endif

