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
#ifndef __BAP_SERVICE_H__
#define __BAP_SERVICE_H__

#include "bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

void bap_global_init(void);
void bap_set_security_requirements(uint16_t connhdl);

/**
 * BAP CIS and BIS
 *
 */

#define BAP_TOTAL_CIG_COUNT 8
#define BAP_MAX_CIS_PER_CIG 8
#define BAP_TOTAL_BIG_COUNT 8
#define BAP_MAX_BIS_PER_BIG 8

#define BAP_INVALID_CIG_ID 0xFF
#define BAP_INVALID_CIS_ID 0xFF
#define BAP_INVALID_BIG_ID 0xFF
#define BAP_INVALID_BIS_ID 0xFF

#define BAP_ISO_CODEC_CFG_MAX_LEN 30

/// Minimum Transport Latency (in milliseconds)
#define BAP_ISO_MIN_TRANS_LATENCY                (0x0005)
/// Maximum Transport Latency (in milliseconds)
#define BAP_ISO_MAX_TRANS_LATENCY                (0x0FA0)

/// Minimum ISO Interval value (in units of 1.25 ms)
#define BAP_ISO_MIN_INTERVAL                     (0x0004)
/// Maximum ISO Interval value (in units of 1.25 ms)
#define BAP_ISO_MAX_INTERVAL                     (0x0C80)

/// Maximum SDU Size (in octets)
#define BAP_ISO_MAX_SDU_SIZE                     (0xFFF)
/// Minimum SDU Interval (in microseconds)
#define BAP_ISO_MIN_SDU_INTERVAL                 (0x000FF)
/// Maximum SDU Interval (in microseconds)
#define BAP_ISO_MAX_SDU_INTERVAL                 (0xFFFFF)

/// Maximum number of retransmission
#define BAP_CIS_MAX_RTN                          (0xFF)

/// Initilized number of configs
#define BAP_CIS_MAX_UPDATE_CONFIGS               (0x05)

#define BAP_BANDS_REQ_LEN                        (0x08)

/// Isochronous PDU Framing mode
enum bap_iso_frame
{
    /// Unframed mode
    BAP_ISO_UNFRAMED_MODE = 0,
    /// Framed mode
    BAP_ISO_FRAMED_MODE,

    BAP_ISO_FRAME_MODE_MAX,
};

enum bap_direction
{
    BAP_DIRECTION_MIN = 0,
    /// Direction sink
    BAP_DIRECTION_SINK = BAP_DIRECTION_MIN,
    /// Direction src
    BAP_DIRECTION_SRC,

    BAP_DIRECTION_MAX,
};

enum bap_phy_coded_rates_bf
{
    // Coded PHY S=8
    BAP_PHY_RATES_BIT_CODED_S8 = 0x01,
    // Coded PHY S=2
    BAP_PHY_RATES_BIT_CODED_S2 = 0x02,
    // Coded PHY Rates bit mask
    BAP_PHY_RATES_BIT_CODED_MASK = 0x03,
};

enum bap_phy_hdt_rates_bf
{
    // LE HDT PHY HDT2
    BAP_PHY_RATES_BIT_LE_HDT_2 = 0x01,
    // LE HDT PHY HDT3
    BAP_PHY_RATES_BIT_LE_HDT_3 = 0x02,
    // LE HDT PHY HDT4
    BAP_PHY_RATES_BIT_LE_HDT_4 = 0x04,
    // LE HDT PHY HDT5
    BAP_PHY_RATES_BIT_LE_HDT_5 = 0x08,
    // LE HDT PHY HDT7.5
    BAP_PHY_RATES_BIT_LE_HDT_7_5 = 0x10,
    // LE HDT PHY Rates bit mask
    BAP_PHY_RATES_BIT_LE_HDT_MASK = 0x1F,
};

/// Bit position definition for allowed/preferred bands
enum bap_band_bit_bf
{
    /// Byte 0 (Bits 0~7):
    ///   7   6   5      4        3       2       1        0
    /// +---+---+---+---------+-------+-------+-------+----------+
    /// |   |   |   | BAND3_4 | BAND4 | BAND3 | BAND1 | 2.4G ISM |
    /// +---+---+---+---------+-------+-------+-------+----------+

    /// GFSK ISM Band
    BAP_BAND_BIT_2_4G           = 0x01,
    /// High Band 1
    BAP_BAND_BIT_HIGH_1         = 0x02,
    /// High Band 3
    BAP_BAND_BIT_HIGH_3         = 0x04,
    /// High Band 4
    BAP_BAND_BIT_HIGH_4         = 0x08,
    /// High Band 3_4
    BAP_BAND_BIT_HIGH_3_4       = 0x10,
    /// BAP Bands mask
    BAP_BAND_BIT_ALL_MASK       = 0x1F,
    /// Reserved
    BAP_BAND_BIT_RFU_MASK       = 0xE0,
};

enum bap_cis_update_state
{
    // 0x00 Label is created.
    BAP_CIS_UPDATE_STATE_CREATED = 0x00,
    // 0x01 Label update is to be initiated.
    BAP_CIS_UPDATE_STATE_INITIATED = 0x01,
    // 0x02 Label update is completed.
    BAP_CIS_UPDATE_STATE_COMPLETED = 0x02,
    // 0x03 Label is removed.
    BAP_CIS_UPDATE_STATE_REMOVED = 0x03,
    // 0xFF Invalid update state
    BAP_CIS_UPDATE_STATE_INVALID = 0xFF,
};

typedef struct bap_iso_stream_t bap_iso_stream_t;

typedef struct {
    uint32_t cig_sync_delay_us; // 0xEA to 0x7F_FFFF, max us for transmission of PDUs of all CISes in a CIG event
    uint32_t cis_sync_delay_us; // 0xEA to 0x7F_FFFF, max us for transmission of PDUs of the specified CIS in a CIG event
    uint32_t transport_latency_c2p_us; // us, 0xEA to 0x7F_FFFF, the actual transport latency us from C btc to P btc
    uint32_t transport_latency_p2c_us; // us, 0xEA to 0x7F_FFFF, the actual transport latency us from P btc to C btc
    uint8_t tx_phy_c2p; // the tx PHY of packets from C to P
    uint8_t tx_phy_p2c; // the tx PHY of packets from P to C
    uint8_t nse; // 0x01 to 0x1F, max number of subevents in each ISO event (CIS event)
    uint8_t bn_c2p; // 0x00 no ISO data from C to P, 0x01 to 0x0F BN for C to P transmission
    uint8_t bn_p2c; // 0x00 no ISO data from P to C, 0x01 to 0x0F BN for P to C transmission
    uint8_t ft_c2p; // 0x01 to 0xFF, flush timeout in multiples of ISO_Interval for each payload sent from C to P
    uint8_t ft_p2c; // 0x01 to 0xFF, flush timeout in multiples of ISO_Interval for each payload sent from P to C
    uint16_t max_pdu_c2p; // 0x00 to 0xFB, max octets of the pdu payload from C LL to P LL, HDT max up to 0x1FEF
    uint16_t max_pdu_p2c; // 0x00 to 0xFB, max octets of the pdu payload from P LL to C LL, HDT max up to 0x1FEF
    uint16_t iso_interval_1_25ms; // 0x04 to 0x0C80, per 1.25ms, 5ms to 4s, CIS anchor points interval
    /// Below are Core Spec 6.0 present parameters, other version may be invalid data
    uint32_t sub_interval_us; // 0:NSE=1. Time between the start of consecutive subevents in a CIS event Range: 0x000190 to ISO_Interval×1250 – 1
    uint16_t max_sdu_c2p; // Maximum size, in octets, of the payload from the Central’s Host. Range: 0 to 0x0FFF
    uint16_t max_sdu_p2c; // Maximum size, in octets, of the payload from the Peripheral’s Host. Range: 0 to 0x0FFF
    uint32_t sdu_interval_us_c2p; // Time between the start of consecutive SDUs sent by the Central. Range: 0x0000FF to 0x0FFFFF
    uint32_t sdu_interval_us_p2c; // Time between the start of consecutive SDUs sent by the Peripheral. Range: 0x0000FF to 0x0FFFFF
    uint8_t framing; // 0x00:Unframed PDUs, 0x01:Framed PDUs (Segmentable mode), Core Spec 6.0: 0x02 framed (Unsegmented mode)
    /// Below are HDT present parameters, other version may be invalid data
    uint16_t rates_bf_c2p; // Multiple rates, specifies the set of contiguous rates, bit 0 - S=8/HDT2, 1 - S=2/HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint16_t rates_bf_p2c; // Multiple rates, specifies the set of contiguous rates, bit 0 - S=8/HDT2, 1 - S=2/HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint8_t encryption_enabled; // Encryption is enabled or disabled on the CIS
    uint8_t mic_length; // MIC length, 0x00 - 32bits, 0x01 - 64bits, 0x02 - 128bits
} bap_cis_timing_t;

typedef struct {
    uint32_t big_sync_delay_us; // 0xEA to 0x7F_FFFF, max time in us for tx PDUs of all BISes in a BIG event, not in sync device
    uint32_t transport_latency_big_us; // 0xEA to 0x7F_FFFF, the actual transport latency in us
    uint8_t nse; // 0x01 to 0x1F, num of subevents in each BIS event in the BIG
    uint8_t bn; // 0x01 to 0x07, the number of new payloads in each BIS event
    uint8_t pto; // 0x00 to 0x0F, offset used for pre-transmissions
    uint8_t irc; // 0x01 to 0x0F, num of times a payload is transmitted in a BIS event
    uint16_t max_pdu_size; // 0x01 to 0xFB, max octets of the PDU payload, HDT max up to 0x1FEF
    uint16_t iso_interval_1_25ms; // 0x04 to 0x0C80, per 1.25ms, 5ms to 4s, BIG anchor points interval
    /// Only valid when phy bit set Coded or/ and HDT
    uint16_t rates_bf; // Multiple rates, specifies the set of contiguous rates, bit 0 - S=8/HDT2, 1 - S=2/HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint8_t encryption_enabled; // Encryption is enabled or disabled on the BIG
    uint8_t mic_length; // MIC length, 0x00 - 32bits, 0x01 - 64bits, 0x02 - 128bits
} bap_bis_timing_t;

typedef struct {
    /// Packet Sequence Number
    uint16_t pkt_seq_num;
    /// TX time stamp in ms
    uint32_t tx_timestamp_ms;
    /// Time offset in ms
    uint32_t time_offset_ms;
} bap_iso_tx_sync_info_t;

typedef struct {
    /// Unacked packets from CIS TX
    uint32_t tx_unacked_packets;
    /// Flushed packets from CIS TX
    uint32_t tx_flushed_packets;
    /// Packets tx in last subevt from CIS peripheral
    uint32_t tx_last_subevent_packets;
    /// Packets retransimitted from CIS TX
    uint32_t retransmitted_packets;
    /// CRC error packets from CIS or BIS RX
    uint32_t crc_error_packets;
    /// Packets lost from CIS flush point or BIS end event RX
    uint32_t rx_unreceived_packets;
    /// Packets retransmitted from CIS RX
    uint32_t duplicate_packets;
} bap_iso_quality_info_t;

typedef struct {
    uint8_t cig_id;
    uint8_t cis_count;
    uint8_t cis_id[BAP_MAX_CIS_PER_CIG];
    uint16_t cis_handle[BAP_MAX_CIS_PER_CIG];
} bap_cig_opened_t;

typedef struct {
    uint8_t cig_id;
} bap_cig_closed_t;

typedef struct {
    uint8_t error_code;
    const bap_iso_stream_t *stream;
    const bap_cis_timing_t *timing;
    uint8_t config_index;
    uint8_t trans_latency_grp_index;
} bap_cis_opened_t;

typedef struct {
    uint8_t error_code;
    const bap_iso_stream_t *stream;
} bap_cis_closed_t;

typedef struct {
    uint8_t error_code;
    const bap_iso_stream_t *stream;
} bap_cis_open_req_t;

typedef bap_cis_closed_t bap_cis_rejected_t;

typedef struct {
    uint8_t big_id;
    uint8_t bis_count;
    bool is_broadcaster;
    uint8_t pa_train_adv_handle;
    uint16_t err_code;
    uint16_t sync_handle;
    const bap_iso_stream_t *stream[BAP_MAX_BIS_PER_BIG];
    const bap_bis_timing_t *timing;
} bap_big_opened_t;

typedef struct {
    uint8_t big_id;
    uint16_t err_code;
    uint16_t sync_handle;
} bap_big_closed_t;

typedef struct {
    uint8_t error_code;
    bool tx_path_setup;
    bool rx_path_setup;
    const bap_iso_stream_t *stream;
} bap_iso_path_setup_t;

typedef struct {
    uint8_t cig_id;
    uint8_t config_index;
    uint16_t cis_hdl;
} bap_cig_update_req_t;

typedef struct {
    /// CIS update status
    uint8_t update_status;
    /// Indicates the configuration index to which the Label_ID belongs.
    uint8_t config_index;
    /// Transport latency group identifier associated with the Config_ID.
    uint8_t trans_latency_grp_index;
    //// @see enum bap_cis_update_state
    uint8_t update_state;
    /// Packet sequence number of the first SDU sequence number that can be transmitted only after the update instant.
    uint16_t update_pkt_seq_number;
    /// CIS stream
    const bap_iso_stream_t *stream;
    /// Update timing
    const bap_cis_timing_t *timing;
} bap_cis_upd_state_t;

typedef struct {
    /// CIS configurations add or remove options status
    uint8_t status;
    /// CIG ID
    uint8_t cig_id;
    /// Config Index
    uint8_t config_index;
    /// Transport latency group index
    uint8_t trans_latency_grp_index;
} bap_cig_upd_cfg_t;

typedef struct {
    /// Read iso tx sync cmd cmpl status
    uint8_t error_code;
    /// CIS or BIS stream
    const bap_iso_stream_t *stream;
    /// ISO Tx sync info
    bap_iso_tx_sync_info_t tx_sync;
} bap_iso_tx_sync_t;

typedef struct {
    /// ISO quality report status
    uint8_t error_code;
    /// CIS or BIS stream
    const bap_iso_stream_t *stream;
    /// Read iso quality cmd cmpl
    bool iso_quality_read;
    /// ISO quality info
    bap_iso_quality_info_t quality;
} bap_iso_quality_t;

typedef bap_big_closed_t bap_big_sync_t;

typedef union {
    void *param_ptr;
    bap_cig_opened_t *cig_opened;
    bap_cig_opened_t *cig_update;
    bap_cig_closed_t *cig_closed;
    bap_cis_opened_t *cis_opened;
    bap_cis_closed_t *cis_closed;
    bap_cis_open_req_t *cis_open_req;
    bap_cis_rejected_t *cis_rejected;
    bap_big_opened_t *big_opened;
    bap_big_closed_t *big_closed;
    bap_iso_path_setup_t *iso_path_setup;
    bap_iso_path_setup_t *iso_path_removed;
    bap_cig_update_req_t *cig_update_req;
    bap_cis_upd_state_t *cis_upd_state;
    bap_cig_upd_cfg_t *upd_cfg_added;
    bap_cig_upd_cfg_t *upd_cfg_removed;
    bap_iso_tx_sync_t *iso_tx_sync;
    bap_iso_quality_t *iso_quality;
    bap_big_sync_t *big_sync_start;
} bap_event_param_t;

typedef enum {
    BAP_EVENT_CIG_OPENED = BT_EVENT_BAP_EVENT_START,
    BAP_EVENT_CIG_UPDATE,
    BAP_EVENT_CIG_CLOSED,
    BAP_EVENT_CIS_OPENED,
    BAP_EVENT_CIS_CLOSED,
    BAP_EVENT_CIS_OPEN_REQ,
    BAP_EVENT_CIS_REJECTED,
    BAP_EVENT_BIG_OPENED,
    BAP_EVENT_BIG_CLOSED,
    BAP_EVENT_ISO_PATH_SETUP,
    BAP_EVENT_ISO_PATH_REMOVED,
    BAP_EVENT_CIG_UPDATE_REQ,
    BAP_EVENT_CIS_UPD_STATE,
    BAP_EVENT_CIG_CFG_ADDED,
    BAP_EVENT_CIG_CFG_REMOVED,
    BAP_EVENT_ISO_TX_SYNC,
    BAP_EVENT_ISO_QUALITY,
    BAP_EVENT_BIG_SYNC_START,
} bap_event_t;

typedef int (*bap_event_callback_t)(uintptr_t group_id, bap_event_t event, bap_event_param_t param);

typedef struct {
    uint8_t is_opened: 1;
    uint8_t is_central: 1;
    uint8_t is_broadcaster: 1;
    uint8_t cis_stream: 1;
    uint8_t tx_path_setup: 1;
    uint8_t rx_path_setup: 1;
} bap_iso_flag_t;

typedef struct bap_iso_stream_t {
    bap_iso_flag_t iso_flag;
    uint8_t group_id; // cig or big id
    uint8_t stream_id; // cis or bis id
    uint8_t iso_conidx; // cis or bis index in group
    uint16_t iso_handle; // cis_handle or bis_handle
    uint16_t connhdl; // acl_handle or adv_handle or sync_handle
    bap_event_callback_t bap_callback;
} bap_iso_stream_t;

typedef struct {
    uint32_t sdu_interval_c2p_us; // 0xFF to 0x0F_FFFF, SDU interval from the C Host for all CISes in CIG
    uint32_t sdu_interval_p2c_us; // 0xFF to 0x0F_FFFF, SDU interval from the P host for all CISes in CIG
    uint8_t worst_case_sca; // worst case sleep clock accuracy of all the Peripherals that will participate in the CIG
    uint8_t packing; // 0x00 sequential, 0x01 interleaved, this is a recommendation the controller may ignore
    uint8_t framing; // 0x00 unframed, 0x01 framed (Segmentable mode), Core Spec 6.0: 0x02 framed (Unsegmented mode)
    uint16_t max_transport_latency_c2p_ms; // 0x05 to 0x0FA0, max transport latency from C btc to P btc, ignored for test cmd
    uint16_t max_transport_latency_p2c_ms; // 0x05 to 0x0FA0, max transport latency from C btc to P btc, ignored for test cmd
    uint8_t test_ft_c2p; // 0x01 to 0xFF, flush timeout in multiples of ISO_Interval for each payload sent from C to P
    uint8_t test_ft_p2c; // 0x01 to 0xFF, flush timeout in multiples of ISO_Interval for each payload sent from P to C
    uint16_t test_iso_interval_1_25ms; // 0x04 to 0x0C80, per 1.25ms, 5ms to 4s, CIS anchor points interval
    /// Only valid when IPU
    uint16_t anchor_upd_buffer_time_us; // Additional buffer time us inc when calc the CIG_Sync_Delay to handle any CIS anchor point updates
} bap_cig_param_t;

typedef struct {
    uint16_t max_sdu_c2p; // 0x0000 to 0x0FFF, max octets of the sdu payload from C host
    uint16_t max_sdu_p2c; // 0x0000 to 0x0FFF, max octets of the sdu payload from P Host
    uint8_t phy_bits_c2p; // bit 0 - C TX PHY is LE 1M, bit 1 - LE 2M, bit 2 - LE Coded, host shall set at least one bit
    uint8_t phy_bits_p2c; // bit 0 - P TX PHY is LE 1M, bit 1 - LE 2M, bit 2 - LE Coded, host shall set at least one bit
    uint8_t rtn_c2p; // retx number of every CIS Data PDU from C to P before ack or flushed, just recommendation, ignore for test
    uint8_t rtn_p2c; // retx number of every CIS Data PDU from P to C before ack or flushed, just recommendation, ignore for test
    uint16_t test_max_pdu_c2p; // 0x00 to 0xFB, max octets of the pdu payload from C LL to P LL
    uint16_t test_max_pdu_p2c; // 0x00 to 0xFB, max octets of the pdu payload from P LL to C LL
    uint8_t test_nse; // 0x01 to 0x1F, max number of subevents in each CIS event
    uint8_t test_bn_c2p; // 0x00 no ISO data from C to P, 0x01 to 0x0F BN for C to P transmission
    uint8_t test_bn_p2c; // 0x00 no ISO data from P to C, 0x01 to 0x0F BN for P to C transmission
    uint8_t cis_id; // only valid when update cis configure
    /// Only valid when phy bit set Coded or/ and HDT
    uint8_t coded_rates_bf_c2p; // bit 0 - S=8, 1 - S=2
    uint8_t coded_rates_bf_p2c; // bit 0 - S=8, 1 - S=2
    uint16_t hdt_rates_bf_c2p; // bit 0 - HDT2, 1 - HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint16_t hdt_rates_bf_p2c; // bit 0 - HDT2, 1 - HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint8_t hdt_mic_length; // MIC length, 0x01 - 64bits, 0x02 - 128bits
    uint8_t hdt_pkt_fmt; // 0x00: Any format pref, 0x01: Format 0, 0x02: Format 1
    uint8_t hdt_pld_window_size_c2p; // 1 to 4 Size of the transmit payload window size c 2 p
    uint8_t hdt_pld_window_size_p2c; // 1 to 4 Size of the transmit payload window size p 2 c
    uint8_t bands[BAP_BANDS_REQ_LEN]; // Indicates the band in which the CIS is to be created @see bap_band_bit_bf
} bap_cis_config_t;

typedef struct {
    const bap_cis_config_t *cfg;
} bap_cis_param_t;

typedef struct {
    /// CIG ID
    uint8_t cig_id;
    /// Connection Handle of the CIS in the CIG. Only valid in Periperal Role
    uint16_t cis_hdl;
    /// Indicates the configuration index used for the update.
    uint8_t config_index;
    /// Minimum offset, in units of 1.25 milliseconds, between the time when this
    /// command is received and the start time of the CIS event associated with the update instant 
    uint16_t update_offset_1_25ms;
    /// The time offset to the anchor point of all the CIS(es) in the CIG in units of microseconds (signed integer)
    int16_t test_anchor_offset_us;
    /// 0x01 Perform a fast update on the CIG, 0x00, Do not perform a fast update on the CIG
    uint8_t test_fast_update_flag;
} bap_update_cig_param_t;

typedef struct {
    /// Indicates the CIG configuration group index, 0x00 to 0x7F
    uint8_t config_group_index;
    /// Transport Latency group index
    uint8_t trans_latency_grp_index;
    /// 0xFF to 0x0F_FFFF, SDU interval for all CISes in CIG
    uint32_t sdu_interval_c2p_us;
    uint32_t sdu_interval_p2c_us;
    /// worst case sleep clock accuracy of all the Peripherals that will participate in the CIG
    uint8_t worst_case_sca;
    /// 0x00 sequential, 0x01 interleaved, this is a recommendation the controller may ignore
    uint8_t packing;
    /// 0x00 unframed, 0x01 framed (Segmentable mode), Core Spec 6.0: 0x02 framed (Unsegmented mode)
    uint8_t framing;
    /// 0x05 to 0x0FA0, max transport latency, ignored for test cmd
    uint16_t max_transport_latency_c2p_ms;
    uint16_t max_transport_latency_p2c_ms;
    /// 0x01 to 0xFF, flush timeout in multiples of ISO_Interval for each payload
    uint8_t test_ft_c2p;
    uint8_t test_ft_p2c;
    /// 0x04 to 0x0C80, per 1.25ms, 5ms to 4s, CIS anchor points interval
    uint16_t test_iso_interval_1_25ms;
    /// The additional buffer time in microseconds to be included in the CIG_Sync_Delay to handle any CIS anchor point updates
    uint16_t test_anchor_upd_buf_time_us;
} bap_cig_update_cfg_t;

typedef struct {
    /// CIS handle
    uint16_t cis_hdl;
    /// 0x01 to 0x1F, max number of subevents in each CIS event
    uint8_t test_nse;
    /// 0x0000 to 0x0FFF, max octets of the sdu payload
    uint16_t max_sdu_c2p;
    uint16_t max_sdu_p2c;
    /// 0x00 to 0xFB, max octets of the pdu payload from C LL to P LL
    uint16_t test_max_pdu_c2p;
    uint16_t test_max_pdu_p2c;
    /// bit 0 - C TX PHY is LE 1M, bit 1 - LE 2M, bit 2 - LE Coded, host shall set at least one bit
    /// Test cmd should only set one bit
    uint8_t phy_bits_c2p;
    uint8_t phy_bits_p2c;
    /// 0x00 no ISO data, 0x01 to 0x0F BN for transmission
    uint8_t test_bn_c2p;
    uint8_t test_bn_p2c;
    /// retx number of every CIS Data PDU before ack or flushed, just recommendation, ignore for test
    uint8_t rtn_c2p;
    uint8_t rtn_p2c;
    /// bit 0 - Coded S=8, 1 - Coded S=2
    uint8_t coded_rates_bf_c2p;
    uint8_t coded_rates_bf_p2c;
    /// bit 0 - HDT2, 1 - HDT3, 2 - HDT4, 3 - HDT6, 4 - HDT7.5
    uint16_t hdt_rates_bf_c2p;
    uint16_t hdt_rates_bf_p2c;
    /// MIC length, 0x01 - 64bits, 0x02 - 128bits
    uint8_t hdt_mic_length;
    /// 1 to 4 Size of the transmit payload window size c 2 p
    uint8_t test_hdt_pld_win_size_c2p;
    /// 1 to 4 Size of the transmit payload window size p 2 c
    uint8_t test_hdt_pld_win_size_p2c;
} bap_cis_upd_cfg_t;

typedef struct {
    const bap_cis_upd_cfg_t *cfg;
} bap_cis_update_cfg_t;

// These cmds below are used by IPU
bt_status_t bap_read_cis_update_capabilities(void);
bt_status_t bap_set_default_cis_update_params(uint16_t update_offset_1_25ms);
bt_status_t bap_add_cig_update_config(uint8_t cig_id, uint8_t config_index, const bap_cig_update_cfg_t *cig,
                                      uint8_t cis_count, const bap_cis_update_cfg_t *cis, bool use_test_cmd);
bt_status_t bap_remove_cig_update_config(uint8_t cig_id, uint8_t config_index);
bt_status_t bap_update_cig_cis(bool is_central, bool use_test_cmd, const bap_update_cig_param_t *params);
bt_status_t bap_accept_cig_update_request(uint8_t cig_id, uint16_t cis_hdl, uint8_t config_index,
                                          uint8_t update_status, uint16_t update_offset);

uint8_t bap_set_cig_parameters(bap_event_callback_t cb, const bap_cig_param_t *cig, const bap_cis_param_t *cis, uint8_t cis_count, bool use_test_cmd);
bt_status_t bap_add_cis_configure(uint8_t cig_id, const bap_cis_param_t *cis, uint8_t cis_count);
bt_status_t bap_update_cis_configure(uint8_t cig_id, const bap_cis_param_t *cis, uint8_t cis_count);
bt_status_t bap_remove_cig(uint8_t cig_id);
bt_status_t bap_create_cis(uint16_t cis_handle, uint16_t connhdl);
bt_status_t bap_create_multi_cis(uint8_t cis_count, const uint16_t *cis_handle, const uint16_t *connhdl);
bt_status_t bap_create_multi_cis_use_cfg(uint8_t cfg_id, uint8_t cis_count, const uint16_t *cis_handle, const uint16_t *connhdl);
bt_status_t bap_register_cis_callback(uint16_t connhdl, bap_event_callback_t cb);
bt_status_t bap_accept_cis_request(uint16_t cis_handle, bool accept);
bt_status_t bap_disconnect_cis(uint16_t cis_handle);
bt_status_t bap_disconnect_associated_cis(uint16_t connhdl);

typedef struct {
    uint8_t bis_count; // 0x01 to 0x1F
    uint8_t phy_bits; // bit 0: transmitter phy is LE 1M, bit 1: LE 2M, bit 2: LE Coded, bit 4: LE HDT, Host shall set at least one bit
    uint16_t max_sdu_size; // 0x01 to 0x0FFFF, max octets of an SDU
    uint32_t sdu_interval_us; // 0xFF to 0x0F_FFFF, the interval in us of periodic SDUs
    uint8_t packing; // 0x00 sequential, 0x01 interleaved, just recommendation
    uint8_t framing; // 0x00 unframed, 0x01 framed (Segmentable mode), Core Spec 6.0: 0x02 framed (Unsegmented mode)
    uint8_t broadcast_code[16]; // used to derive the session key that is used to encrypt and decrpt BIS payloads
    uint8_t encryption; // 0x00 unencrypted, 0x01 encrypted
    uint8_t rtn; // 0x00 to 0x1E, retrans num of every BIS data PDU, just recommend, ignored for test cmd
    uint16_t max_transport_latency_us; // 0x05 to 0x0FA0, max transport latency in us, includes pre-transmissions, ignored for test cmd
    uint16_t test_iso_interval_1_25ms; // 0x04 to 0x0C80, per 1.25ms, 5ms to 4s, interval between BIG anchor points
    uint16_t test_max_pdu_size; // 0x01 to 0xFB, max octets of PDU payload
    uint8_t test_nse;// 0x01 to 0x1F, total number of subevents in each interval of each BIS in the BIG
    uint8_t test_bn; // 0x01 to 0x07, number of new payloads in each interval for each BIS
    uint8_t test_irc; // 0x01 to 0x0F, number of times the scheduled payloads are transmitted in a given event
    uint8_t test_pto; // 0x00 to 0x0F, offset used for pre-transmissions
    /// Only valid when phy bit set Coded or/ and HDT
    uint16_t coded_rates_bf; // bit 0 - S=8, 1 - S=2
    uint16_t hdt_rates_bf; // bit 0 - HDT2, 1 - HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
    uint8_t hdt_mic_length; // 0x00 - 32bits, 0x01 - 64bits, 0x02 - 128bits
    uint8_t hdt_pkt_fmt; // 0x00: Any format pref, 0x01: Format 0, 0x02: Format 1
    uint8_t hdt_blocks_per_pld; // 0 to 16, Number of blocks per payload to be used on the BIS over LE HDT PHY by the local Controller
} bap_big_param_t;

typedef struct {
    uint8_t bis_count; // 0x01 to 0x1F, total number of BISes to synchronize
    uint8_t bis_index[BAP_MAX_BIS_PER_BIG]; // 0x01 to 0x1F, index of a BIS in the BIG
    uint16_t big_sync_timeout; // 0x0A to 0x4000, per 10ms, 100ms to 163.84s, sync timeout for the BIG
    uint8_t broadcast_code[16]; // used for deriving the session key for decrypting payloads of BISes in the BIG
    uint8_t encryption; // 0x00 unencrypted, 0x01 encrypted
    uint8_t mse; // 0x00 controler can schedule reception of any num of se up to NSE, 0x01 to 0x1F max num of se should be used
} bap_big_sync_param_t;

bt_status_t bap_create_big(bap_event_callback_t cb, uint8_t pa_train_adv_handle, const bap_big_param_t *big, bool use_test_cmd);
bt_status_t bap_terminate_big(uint8_t big_id);
bt_status_t bap_create_big_sync(bap_event_callback_t cb, uint16_t sync_handle, const bap_big_sync_param_t *big);
bt_status_t bap_terminate_big_sync(uint8_t big_id);
bt_status_t bap_terminate_big_sync_by_sync_hdl(uint16_t sync_handle);
bt_status_t bap_set_big_sec_level(uint8_t big_id, uint8_t sec_level);

typedef struct bap_big_info
{
    /// Value of the SDU interval in microseconds (Range 0x0000FF-0x0FFFFF)
    uint32_t  sdu_interval;
    /// Value of the ISO Interval (1.25 ms unit)
    uint16_t  iso_interval;
    /// Value of the maximum PDU size (Range 0x0000-0x00FB)
    uint16_t  max_pdu;
    /// VValue of the maximum SDU size (Range 0x0000-0x0FFF)
    uint16_t  max_sdu;
    /// Number of BIS present in the group (Range 0x01-0x1F)
    uint8_t   num_bis;
    /// Number of sub-events (Range 0x01-0x1F)
    uint8_t   nse;
    /// Burst number (Range 0x01-0x07)
    uint8_t   bn;
    /// Pre-transmit offset (Range 0x00-0x0F)
    uint8_t   pto;
    /// Initial retransmission count (Range 0x01-0x0F)
    uint8_t   irc;
    /// PHY used for transmission (0x01: 1M, 0x02: 2M, 0x03: Coded, All other values: RFU)
    uint8_t   phy;
    /// Framing mode (0x00: Unframed, 0x01: Framed (Segmentable mode),
    /// Core Spec 6.0: 0x02 framed (Unsegmented mode), All other values: RFU)
    uint8_t   framing;
    /// True if broadcast isochronous group is encrypted, False otherwise
    bool      encrypted;
} bap_big_info_t;

typedef struct {
    uint32_t controller_delay_us;
    uint8_t codec_id[5];
    uint16_t max_trans_latency_ms;
    uint16_t max_sdu_size;
    uint8_t codec_cfg_len;
    uint8_t codec_cfg[BAP_ISO_CODEC_CFG_MAX_LEN];
} bap_iso_param_t;

bt_status_t bap_setup_iso_tx_data_path(uint16_t iso_handle, const bap_iso_param_t *param);
bt_status_t bap_setup_iso_rx_data_path(uint16_t iso_handle, const bap_iso_param_t *param);
bt_status_t bap_remove_iso_data_path(uint16_t iso_handle);
bt_status_t bap_remove_iso_rx_data_path(uint16_t iso_handle);
bt_status_t bap_remove_iso_tx_data_path(uint16_t iso_handle);

bt_status_t bap_read_iso_tx_sync_info(uint16_t iso_handle);
bt_status_t bap_read_iso_link_quality(uint16_t iso_handle);

#ifdef __cplusplus
}
#endif
#endif /* __BAP_SERVICE_H__ */
