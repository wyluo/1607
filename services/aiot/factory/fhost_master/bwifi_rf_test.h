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

#ifndef BWIFI_RF_TEST_H
#define BWIFI_RF_TEST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <string.h>
#include "plat_types.h"

enum RF_TEST_TRX_TYPE {
    RF_TEST_RX_NORMAL,      // besphy mac_rx
    RF_TEST_RX_MAC_BYPASS,  // besphy rx
    RF_TEST_TX_NORMAL,      // besphy mac_tx
    RF_TEST_TX_MAC_BYPASS,  // besphy tx
    RF_TEST_TX_TONE,
    RF_TEST_DC_TONE,
};

enum TX_RATE {
    /* 11B modulation */
    RATE_1M = 0,
    RATE_2M,
    RATE_5_5M,
    RATE_11M,
    /* 11a/g modulation */
    RATE_OFDM6 = 6,
    RATE_OFDM9,
    RATE_OFDM12,
    RATE_OFDM18,
    RATE_OFDM24,
    RATE_OFDM36,
    RATE_OFDM48,
    RATE_OFDM54,
    /* 11n ht20/40 modulation */
    RATE_HT_MCS0 = 14,
    RATE_HT_MCS1,
    RATE_HT_MCS2,
    RATE_HT_MCS3,
    RATE_HT_MCS4,
    RATE_HT_MCS5,
    RATE_HT_MCS6,
    RATE_HT_MCS7,
    /* 11ac vht20/40/80 modulation */
    RATE_VHT_MCS0 = 22,
    RATE_VHT_MCS1,
    RATE_VHT_MCS2,
    RATE_VHT_MCS3,
    RATE_VHT_MCS4,
    RATE_VHT_MCS5,
    RATE_VHT_MCS6,
    RATE_VHT_MCS7,
    RATE_VHT_MCS8,
    RATE_VHT_MCS9,
    /* 11ax he20/40/80 modulation */
    RATE_HE_MCS0 = 32,
    RATE_HE_MCS1,
    RATE_HE_MCS2,
    RATE_HE_MCS3,
    RATE_HE_MCS4,
    RATE_HE_MCS5,
    RATE_HE_MCS6,
    RATE_HE_MCS7,
    RATE_HE_MCS8,
    RATE_HE_MCS9,
    RATE_HE_MCS10,
    RATE_HE_MCS11,
};

struct RF_TEST_TX_PARAM {
    enum RF_TEST_TRX_TYPE tx_type;  // TX type: tone vs modulated
    uint8_t tx_chan;                // channel
    uint8_t tx_bandwidth;           // bandwidth, 20, 40, 80
    enum TX_RATE tx_rate_id;        // modulated rate id (for modulated TX type)
    uint16_t tx_length;             // packet(frame) length, max: 0xffff
    uint16_t tx_interval;           // packet interval in ms (1~10 ms)
    uint16_t output_power;          // range(0x0000~0x1fff), manual calibration required
    uint8_t tx_da[6];               // destination MAC address of packets sent
    uint8_t own_mac[6];             // MAC address of the device in non-signaling mode
};

struct RF_TEST_TX_RESULT {
    int32_t tx_packets;             // Number of TX packets transmitted
    int32_t tx_retries;             // Number of TX retries happened
    int32_t tx_drops_maxretries;    // Number of TX Packets dropped after maximum retries
    int32_t max_cons_pkts_dropped;   // Number of consecutive packets dropped after maximum retries (this is extension of tx_drops_maxretries)
};

struct RF_TEST_RX_PARAM {
    enum RF_TEST_TRX_TYPE rx_type;  // RX type: mac rx vs macbypass rx
    uint8_t rx_chan;                // channel
    uint8_t rx_bandwidth;           // bandwidth, 20, 40, 80
    uint8_t rx_sa[6];               // source MAC address of packets
    uint8_t rx_da[6];               // destination MAC address of packets
};

struct RF_TEST_RX_RESULT {
    int32_t ackread_count;      // MACBYPASS mode

    int32_t rx_crc_pass;        // Number of RX packets that passed CRC
    int32_t rx_crc_fail;        // Number of RX packets that failed CRC
    int32_t rx_pkt_abort;       // Number of times RX packet aborts happened

    int32_t false_rx_start;     // Number of false rx starts. If valid WLAN packet is received and is dropped due to some reasons.
    int32_t rx_mac_pkt_count;   // Number of RX packets from sepcific device
    int32_t rx_retries;         // Number of RX retries happened
    int32_t rx_rssi;            // The RSSI value of recently received RX packet
    int32_t rx_rssi_avg;        // The RSSI value of recently received RX packet
    int32_t rx_rssi_max;        // The RSSI value of recently received RX packet
    int32_t rx_rssi_min;        // The RSSI value of recently received RX packet
};

/*
 * Rf test tx start, will re-enter the RF test mode
 * @tx_parameters: tx parameters
 * Returns: 0 on success, other on failure
 */
int bwifi_rftest_tx_start(struct RF_TEST_TX_PARAM tx_parameters);

/*
 * Rf test tx stop, it will do besphy tx_suspend first
 * @tx_results: tx results, only for mac tx
 * Returns: 0 on success, other on failure
 */
int bwifi_rftest_tx_stop(struct RF_TEST_TX_RESULT *tx_results);

/*
 * rf test tx resume
 * Returns: 0 on success, other on failure
 */
int bwifi_rftest_tx_resume(void);

/*
 * rf test rx start
 * @rx_parameters: rx_parameters
 * Returns: 0 on success, other on failure
 */
int bwifi_rftest_rx_start(struct RF_TEST_RX_PARAM rx_parameters);

/*
 * Rf test rx stop
 * @tx_results: rx results, only for mac rx
 * Returns: 0 on success, other on failure
 */
int bwifi_rftest_rx_stop(struct RF_TEST_RX_RESULT *rx_results);

/*
 * clear tx/rx results
 */
void bwifi_rftest_trx_result_clear(void);

#ifndef SDIO_WIFI_HOST
void bwifi_rf_test_start(void);
int rf_cmd_process(int argc, char **argv);
#endif
#ifdef __cplusplus
}
#endif

#endif /* BWIFI_RF_TEST_H */

