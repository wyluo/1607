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
 * @brief xxx.
 *
 ****************************************************************************/
#ifndef __BTA_DONGLE_H__
#define __BTA_DONGLE_H__

/****************************** header include ********************************/
#include <stdint.h>
#include "bt_le_types.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/
#define BTA_DONGLE_CONN_DEV_MAX  4
#define BTA_DONGLE_UC_CIG_MAX    2
#define BTA_DONGLE_UC_CIS_MAX    2
#define BTA_DONGLE_IDX_INVALID   0xFF

#define BTA_DONGLE_ADDR_EMPTY(addr) (!(addr[0] || addr[1] || addr[2] |addr[3] || addr[4] || addr[5]))

/*****************************  type defination ********************************/
typedef enum
{
    // No error
    BTA_DONGLE_ERROR_NO = 0,
    // Unknown reason error
    BTA_DONGLE_ERROR_UNKNOW,
    // State error
    BTA_DONGLE_ERROR_STATE,
    // Parameter invalid
    BTA_DONGLE_ERROR_PARAM_INVALID,
    // Operation prohibition
    BTA_DONGLE_ERROR_OPER_PRO,
    // Insufficient resources
    BTA_DONGLE_ERROR_INS_RESOURCES,
    // Insufficient resources
    BTA_DONGLE_ERROR_UNSUPPORT,
    // Role error
    BTA_DONGLE_ERROR_ROLE,
    // Busy error
    BTA_DONGLE_ERROR_BUSY,
    // Busy error
    BTA_DONGLE_ERROR_ALREADY,
} BTA_DONGLE_ERROR_CODE_E;

typedef enum
{
    //
    BTA_DONGLE_DATA_PATH_UNKONW = 0,
    // Linein audio path
    BTA_DONGLE_DATA_PATH_LINEIN,
    // I2S audio path
    BTA_DONGLE_DATA_PATH_I2S,
    // Analog MIC audio path
    BTA_DONGLE_DATA_PATH_AMIC,
    // Digital MIC audio path
    BTA_DONGLE_DATA_PATH_DMIC,
    // USB audio path
    BTA_DONGLE_DATA_PATH_USB,
    // WIFI audio path
    BTA_DONGLE_DATA_PATH_WIFI,
    // A2DP audio path
    BTA_DONGLE_DATA_PATH_A2DP,
    // SCO audio path
    BTA_DONGLE_DATA_PATH_SCO,
    // LEA CIS audio path
    BTA_DONGLE_DATA_PATH_LEA_UC,
    // LEA BIS audio path
    BTA_DONGLE_DATA_PATH_LEA_BC,
    // SMF audio path
    BTA_DONGLE_DATA_PATH_SMF,
    // SPDIF audio path
    BTA_DONGLE_DATA_PATH_SPDIF,
    // User customized audio path
    BTA_DONGLE_DATA_PATH_CUSTOM,
    // MAX audio path
    BTA_DONGLE_DATA_PATH_MAX,
} BTA_DONGLE_DATA_PATH_TYPE_E;

typedef enum
{
    // Dongle service closed state
    BTA_DONGLE_STATE_CLOSED = 0,
    // Dongle service opening state
    BTA_DONGLE_STATE_OPENING,
    // Dongle service opened state
    BTA_DONGLE_STATE_OPENED,
    // Dongle service stream state
    BTA_DONGLE_STATE_STREAM,
    // Dongle service closing state
    BTA_DONGLE_STATE_CLOSEING,
} BTA_DONGLE_STATE_E;

typedef enum
{
    // Dongle service open event type
    BTA_DONGLE_EVENT_OPEN = 0,
    // Dongle service close event type
    BTA_DONGLE_EVENT_CLOSE,
    // Dongle service scan start event type
    BTA_DONGLE_EVENT_START_SCAN,
    // Dongle service scan stop event type
    BTA_DONGLE_EVENT_STOP_SCAN,
    // Dongle service scan result event type
    BTA_DONGLE_EVENT_SCAN_REPORT,
    // Dongle service device connect event type
    BTA_DONGLE_EVENT_DEV_CONN,
    // Dongle service device connect cancel event type
    BTA_DONGLE_EVENT_DEV_CONN_CANCEL,
    // Dongle service device disconnect event type
    BTA_DONGLE_EVENT_DEV_DISCONN,
    // Dongle service stream start event type
    BTA_DONGLE_EVENT_STREAM_START,
    // Dongle service stream stop event type
    BTA_DONGLE_EVENT_STREAM_STOP,
    // Dongle service unicast device event type
    BTA_DONGLE_EVENT_LEA_UC_EVENT,
} BTA_DONGLE_EVENT_E;

typedef enum
{
    // LEA unicast device capability record report event type
    BTA_DONGLE_LEA_UC_EVT_CAPA_RECORD,
    // LEA unicast device available context report event type
    BTA_DONGLE_LEA_UC_EVT_AVA_CONTEXT,
    // LEA unicast device supported context report event type
    BTA_DONGLE_LEA_UC_EVT_SUPP_CONTEXT,
    // LEA unicast device audio location report event type
    BTA_DONGLE_LEA_UC_EVT_AUD_LOCATION,
    // LEA unicast device ASE state report event type
    BTA_DONGLE_LEA_UC_EVT_ASE_STATE,
    // LEA unicast device cis quality report event type
    BTA_DONGLE_LEA_UC_EVT_CIS_QUALITY,
} BTA_DONGLE_LEA_UC_EVT_E;

typedef struct
{
    // Event status,@see BTA_DONGLE_ERROR_CODE_E
    int status;
} bta_dongle_event_generic_t;

typedef struct
{
    // Devices address, length is 6
    uint8_t *addr;
    // Devices address type, only ble dev use
    uint8_t  addr_type;
    // Devices name
    char    *name;
    // Received signal strength indication
    int8_t   rssi;
    // class of device
    uint32_t class_of_device;
    // Private data length, range:0-255
    uint8_t  data_len;
    // Private data
    const uint8_t *data;
} bta_dongle_event_scan_report_t;

typedef struct
{
    // Connect index
    uint8_t con_idx;
    // Connect device result,@see BTA_DONGLE_ERROR_CODE_E
    int status;
    // address
    uint8_t addr[6];
} bta_dongle_event_conn_t;

typedef struct
{
    // Connect index
    uint8_t con_idx;
    // Event status,@see BTA_DONGLE_ERROR_CODE_E
    int     status;
    // Out stream type@BTA_DONGLE_DATA_PATH_TYPE_E
    uint8_t out_type;
} bta_dongle_event_stream_t;

typedef struct
{
    // Sampling frequency bit field
    uint16_t sampling_freq_bf;
    // Frame duration bit field
    uint8_t frame_dur_bf;
    // Channel count bit field
    uint8_t chan_cnt_bf;
    // Frame octet range
    uint16_t frame_octet_min;
    uint16_t frame_octet_max;
    // Maximum number of frame blocks Per SDU
    uint8_t max_frames_sdu;
} bta_dongle_lea_uc_capa_t;

typedef struct
{
    // PAC local index
    uint8_t pac_lid;
    // pac record direction
    uint8_t direction;
    // Total record num in this pac
    uint8_t total_num;
    // Codec ID info
    uint8_t codec_id[5];
    // Codec Capa info
    bta_dongle_lea_uc_capa_t basic;
    // Codec Capa prefer context
    uint16_t preferred_contexts;
} bta_dongle_lea_uc_evt_capa_t;

typedef struct
{
    // Context sink
    uint16_t sink_context;
    // Context src
    uint16_t src_context;
} bta_dongle_lea_uc_evt_ctx_t;

typedef struct
{
    // Direction
    uint8_t direction;
    // Audio location bf
    uint32_t aud_location_bf;
} bta_dongle_lea_uc_evt_aud_loc_t;

typedef struct
{
    // Direction
    uint8_t direction;
    // ASE ID
    uint8_t ase_id;
    // ASE state @see BTA_LEA_ASE_STATE_E
    uint8_t ase_state;
} bta_dongle_lea_uc_evt_ase_t;

typedef struct
{
    // Number of packets transmitted and unacked
    uint32_t tx_unacked_packets;
    // Number of flushed transmitted packets
    uint32_t tx_flushed_packets;
    // Number of packets transmitted during last subevent
    uint32_t tx_last_subevent_packets;
    // Number of retransmitted packets
    uint32_t retx_packets;
    // Number of packets received with a CRC error
    uint32_t crc_error_packets;
    // Number of unreceived packets
    uint32_t rx_unrx_packets;
    // Number of duplicate packets received
    uint32_t duplicate_packets;
} bta_dongle_lea_iso_quality_t;

typedef struct
{
    // Return status
    uint16_t status;
    // CIS handle
    uint16_t cis_hdl;
    // ASE ID Sink
    uint8_t ase_id_sink;
    // ASE ID Source
    uint8_t ase_id_src;
    // CIS quality
    bta_dongle_lea_iso_quality_t quality;
} bta_dongle_lea_uc_evt_cis_qual_t;

typedef struct
{
    // Connect index
    uint8_t con_idx;
    // Event type, @see BTA_DONGLE_LEA_UC_EVT_E
    BTA_DONGLE_LEA_UC_EVT_E event;
    // Event data
    union
    {
        // Capability record
        bta_dongle_lea_uc_evt_capa_t capa_record;
        // Supported context
        bta_dongle_lea_uc_evt_ctx_t supp_context;
        // Available context
        bta_dongle_lea_uc_evt_ctx_t ava_context;
        // Audio location
        bta_dongle_lea_uc_evt_aud_loc_t aud_location;
        // ASE state value
        bta_dongle_lea_uc_evt_ase_t ase_state;
        // CIS quality
        bta_dongle_lea_uc_evt_cis_qual_t cis_quality;
    };
} bta_dongle_event_lea_uc_t;

typedef struct
{
    // event type, @see BTA_DONGLE_EVENT_E
    uint8_t event;
    union
    {
        // Dongle service open event parameter
        bta_dongle_event_generic_t     open;
        // Dongle service close event parameter
        bta_dongle_event_generic_t     close;
        // Dongle service scan start event parameter
        bta_dongle_event_generic_t     start_scan;
        // Dongle service scan stop event parameter
        bta_dongle_event_generic_t     stop_scan;
        // Dongle service scan result event parameter
        bta_dongle_event_scan_report_t scan_report;
        // Dongle service device connect event parameter
        bta_dongle_event_conn_t        dev_conn;
        // Dongle service device connect cancel event parameter
        bta_dongle_event_generic_t     dev_conn_cancel;
        // Dongle service device disconnect event parameter
        bta_dongle_event_conn_t        dev_disconn;
        // Dongle service stream start event parameter
        bta_dongle_event_stream_t      stream_start;
        // Dongle service stream stop event parameter
        bta_dongle_event_stream_t      stream_stop;
        // Dongle service lea unicast device event type
        bta_dongle_event_lea_uc_t      lea_uc_evt;
    } param;
} bta_dongle_event_t;

typedef struct
{
    // AudioFlinger playback sample rate
    uint32_t playback_sample_rate;
    // AudioFlinger playback duration, unit: milliseconds
    uint32_t playback_duration_ms;
    // AudioFlinger playback channel number
    uint8_t  playback_ch_num;
    // AudioFlinger playback bit depth, unit: byte
    uint8_t  playback_bits_byte;

    // AudioFlinger capture sample rate
    uint32_t capture_sample_rate;
    // AudioFlinger capture duration, unit: milliseconds
    uint32_t capture_duration_ms;
    // AudioFlinger capture channel number
    uint8_t  capture_ch_num;
    // AudioFlinger capture bit depth, unit: byte
    uint8_t  capture_bits_byte;
} bta_dongle_path_af_t;

typedef bta_dongle_path_af_t bta_dongle_path_user_t;

typedef struct
{
    // Enable synchronous execution of sending and receiving
    uint8_t  tx_rx_integrated;
} bta_dongle_path_usb_t;

typedef struct
{
    // When capturing audio switch, Automatic switching A2DP <---> SCO
    bool auto_switch;
} bta_dongle_path_a2dp_t;

typedef struct
{
    // Reserved for future use
    uint8_t reserved;
} bta_dongle_path_sco_t;

typedef struct
{
    // Audio encoding type, default LC3, {0x06, 0x00, 0x00, 0x00, 0x00}
    uint8_t  codec_id[5];
    // Number of audio stream groups created, max @see BTA_DONGLE_UC_CIG_MAX
    uint8_t  cig_count;
    struct
    {
        // Service data unit interval, unit: microseconds
        uint16_t sdu_interval_us;
        // Isochronous packet interval, unit: microseconds
        uint16_t iso_interval_us;
        // The flush timeout in multiples of ISO_Interval for each payload sent
        uint8_t  ft;
        // Number of Connected Isochronous Streams, max @see BTA_DONGLE_UC_CIS_MAX
        uint8_t  cis_count;
        struct
        {
            // Maximum number of subevents in each CIS event
            uint8_t  nse;
            // The transmitter PHY of packets,
            // bit 0 - LE 1M, bit 1 - LE 2M, bit 2 - LE Coded, user shall set at least one bit
            uint8_t  phy;
            // The burst number
            uint8_t  bn;
            // Maximum size, in octets, of the SDU of TX
            uint16_t sdu_max_tx;
            // Maximum size, in octets, of the SDU of RX
            uint16_t sdu_max_rx;
            // Maximum size, in octets, of the payload of TX
            uint16_t pdu_max_tx;
            // Maximum size, in octets, of the payload of RX
            uint16_t pdu_max_rx;
            // bit 0 - HDT2, 1 - HDT3, 2 - HDT4, 3 - HDT 6, 4 - HDT 7.5
            uint16_t hdt_rates_bf;
            // MIC length, 0x01 - 64bits, 0x02 - 128bits
            uint16_t hdt_mic_length;
            // 0x00: Any format pref, 0x01: Format 0, 0x02: Format 1
            uint8_t hdt_pkt_fmt;
            // 1 to 4 Size of the transmit payload window size c 2 p
            uint8_t hdt_pld_window_size;
            // Bands request
            uint8_t bands[8];
        } cis_param[BTA_DONGLE_UC_CIS_MAX];
    } cig_param[BTA_DONGLE_UC_CIG_MAX];
} bta_dongle_path_lea_uc_t;

typedef struct
{
    // Local device manufacturer ID
    uint16_t company_id;
    // Local device ID
    uint32_t dev_id;
    // Synchronize volume to the opposite device
    bool     sync_volume;
    // Support link encrypted
    bool     enc;
    // Encrypted key
    uint8_t  enc_key[16];
    // Private data length, range:0-255
    uint8_t  privat_data_len;
    // Private data, Cannot use stack address
    uint8_t *privat_data;
} bta_dongle_path_lea_bc_t;

typedef union
{
    // AudioFlinger path parameter
    bta_dongle_path_af_t     af;
    // USB path parameter
    bta_dongle_path_usb_t    usb;
    // Bluetooth classic a2dp audio parameters
    bta_dongle_path_a2dp_t   a2dp;
    // Bluetooth classic sco audio parameters
    bta_dongle_path_sco_t    sco;
    // Bluetooth low energy unicast audio parameters
    bta_dongle_path_lea_uc_t lea_uc;
    // Bluetooth low energy broadcast audio parameters
    bta_dongle_path_lea_bc_t lea_bc;
    // User input audio patrameters
    bta_dongle_path_user_t   user;
} bta_dongle_path_param_u;

typedef struct
{
    // Manually connect peer device profiles @see bta_dongle_manual_conn_profile
    uint8_t  conn_prf_manual;
    // Audio input source, @see BTA_DONGLE_DATA_PATH_TYPE_E
    uint8_t  input_type;
    // Input path parameter
    bta_dongle_path_param_u input_param;
    // Audio output path, @see BTA_DONGLE_DATA_PATH_TYPE_E
    uint8_t  output_type;
    // Output path parameter
    bta_dongle_path_param_u output_param;
    // Local device name
    const char *dev_name;
    // Event callback
    void (*event_cb)(bta_dongle_event_t *event);
} bta_dongle_open_t;

typedef struct
{
    // Input path parameter
    bta_dongle_path_param_u input_param;
    // Output path parameter
    bta_dongle_path_param_u output_param;
} bta_dongle_reconfig_t;

typedef struct
{
    // Remote device bluetooth address
    uint8_t addr[6];
    // Remote device bluetooth address type, only ble link valid
    uint8_t addr_type;
    // Connection timeout, rnage:0-40900, 0: default value 5120ms, Unit: Milliseconds
    uint32_t timeout_ms;
} bta_dongle_conn_dev_param_t;

typedef struct
{
    // Remote device bluetooth address
    uint8_t addr[6];
    // Force the creation of an audio channel, typically for USB input types
    uint8_t force: 1;
    // Enable data send
    uint8_t source: 1;
    // Enable data receive
    uint8_t sink: 1;
    // Dongle stream additional param
    union
    {
        // Only stream output_type == BTA_DONGLE_DATA_PATH_LEA_UC valid
        struct
        {
            // Group ID where the stream is located,
            uint8_t cig_id;
            // Context type in enable metadata streaming context
            uint16_t context_type;
            // Skip re codec cfg ase if ase is in state >= Codec cfg
            bool skip_reconfig_ase;
        } lea_uc;
    };
} bta_dongle_stream_start_param_t;

typedef struct
{
    // Remote device bluetooth address
    uint8_t addr[6];
    // Dongle stream additional param
    union
    {
        // Only stream output_type == BTA_DONGLE_DATA_PATH_LEA_UC valid
        struct
        {
            // Stop the source direction stream (dongle -> device downlink)
            uint8_t source: 1;
            // Stop the sink direction stream (device mic -> dongle uplink)
            uint8_t sink: 1;
        } lea_uc;
    };
} bta_dongle_stream_stop_param_t;

typedef struct
{
    // BT dongle module state, @see BTA_DONGLE_STATE_E
    uint8_t  state;
    // Scanning Status, 0: stoped, 1: started
    uint8_t  scan_started;
    // Connected device count
    uint8_t  conn_dev_count;
    // Connected device address
    uint8_t conn_dev[BTA_DONGLE_CONN_DEV_MAX][6];
    // Dongle open parameter
    bta_dongle_open_t open_param;
} bta_dongle_info_t;

/*****************************  function declaration ****************************/
/**
 ***************************************************************************
 * @brief Bluetooth dongle open
 * @param[in]  : dongle open parameter
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_open(bta_dongle_open_t *param);

/**
 ***************************************************************************
 * @brief Bluetooth dongle close
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_close(void);

/**
 ***************************************************************************
 * @brief Bluetooth dongle get information
 * @param[in]  : Pointer variable address for saving environment information
 * @param[out] : Obtain module information
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_get_info(const bta_dongle_info_t **info);

/**
 ***************************************************************************
 * @brief Bluetooth scan start
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_scan_start(void);

/**
 ***************************************************************************
 * @brief Bluetooth scan stop
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_scan_stop(void);

/**
 ***************************************************************************
 * @brief Bluetooth connect device
 * @param[in]  : Bluetooth address of the connected target device
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_conn_dev(bta_dongle_conn_dev_param_t *param);

/**
 ***************************************************************************
 * @brief Bluetooth cancel connect device
 * @param[in]  : Bluetooth address of the connected target device
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_conn_dev_cancel(void);

/**
 ***************************************************************************
 * @brief Bluetooth disconnect device
 * @param[in]  : Bluetooth address of the connected target device
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_disconn_dev(uint8_t *addr);

/**
 ***************************************************************************
 * @brief Bluetooth stream start
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_stream_start(bta_dongle_stream_start_param_t *param);

/**
 ***************************************************************************
 * @brief Bluetooth stream stop
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_stream_stop(bta_dongle_stream_stop_param_t *param);

/**
 ***************************************************************************
 * @brief Bluetooth stream reconfig
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_reconfig_param(bta_dongle_reconfig_t *param);

/**
 ***************************************************************************
 * @brief Bluetooth prfiles manually connect
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_manual_conn_profile(const uint8_t *addr);

/**
 ***************************************************************************
 * @brief Bluetooth streams manually disconnect
 * @param[in]  : none
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_disconnect_stream(void);

/**
 ***************************************************************************
 * @brief Read LE Audio unicast client CIS quality
 * @param[in]  ble_addr : BLE address of the connected device
 * @param[in]  ase_id   : ASE ID
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 *          Result is reported asynchronously via BTA_DONGLE_LEA_UC_EVT_CIS_QUALITY event.
 ***************************************************************************
 */
int bta_dongle_lea_uc_read_cis_quality(const uint8_t *ble_addr, uint8_t ase_id);

/**
 ***************************************************************************
 * @brief Get BLE connection RSSI
 * @param[in]  conidx : BLE connection index
 * @param[out] : none
 * @return: RSSI value in dBm, 127 means not supported or invalid
 ***************************************************************************
 */
int8_t bta_dongle_ble_get_rssi(uint8_t conidx);

/**
 ***************************************************************************
 * @brief Register BLE core event callback
 * @param[in]  cb : callback function to receive BLE core events
 * @param[out] : none
 * @return: none
 ***************************************************************************
 */
void bta_dongle_ble_register_event_callback(bt_ble_core_evt_handler_func cb);

/**
 ***************************************************************************
 * @brief Unregister BLE core event callback
 * @param[in]  cb : previously registered callback function
 * @param[out] : none
 * @return: none
 ***************************************************************************
 */
void bta_dongle_ble_unregister_event_callback(bt_ble_core_evt_handler_func cb);

/**
 ***************************************************************************
 * @brief Set le abs volume to peer device
 * @param[in]  ble_addr : BLE address of the connected device,
 *                        if null, means all connected devices
 * @param[in]  tx : Tx direction or Rx direction volume
 * @param[in]  local_vol : Local volume, range [0, DAC VOL MAX]
 * @param[out] : none
 * @return: error code, @see BTA_DONGLE_ERROR_CODE_E
 ***************************************************************************
 */
int bta_dongle_lea_uc_stream_vol_set(const uint8_t *ble_addr, bool tx, uint8_t local_vol);

#endif //__BTA_DONGLE_H__
