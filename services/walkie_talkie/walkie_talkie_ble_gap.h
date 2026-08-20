/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __WALKIE_TALKIE_BLE_GAP_H__
#define __WALKIE_TALKIE_BLE_GAP_H__

#include "walkie_talkie_adaptive_param.h"

#define WALKIE_DEVICE_ID_BASE      (4)    // ADV Active = 0, SCAN Active = 1, PA sync start from 2 ...

#define WALKIE_BIS_MAX             (4)

#define HCI_DBG_WALKIE_TALKIE_CONFLICT_EVT_SUBCODE  0x1F

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    WALKIE_GAP_EXT_ADV,
    WALKIE_GAP_PER_ADV,
} WALKIE_ADV_TYPE_E;

typedef enum
{
    WALKIE_GAP_ADV_RSSI_EA,
    WALKIE_GAP_ADV_RSSI_PA,
} WALKIE_GAP_ADV_RSSI_TYPE;

typedef enum
{
    WALKIE_GAP_NO_STATUS,
    WALKIE_GAP_DEL_ALL_LINK,
    WALKIE_GAP_DEL_ALL_ACTV,
}WALKIE_GAP_STATUS;

typedef enum
{
    WALKIE_GAP_DATA_INVALIE,
    WALKIE_GAP_DATA_DEV_INFO,
    WALKIE_GAP_DATA_START,
    WALKIE_GAP_DATA_AUDIO,
    WALKIE_GAP_DATA_END,
    WALKIE_GAP_DATA_CUSTOM,
    WALKIE_GAP_DATA_MUTE,
} WALKIE_DATA_TYPE_E;

typedef enum
{
    /// gap init complete, para = NULL
    WALKIE_GAP_INIT_DONE,
    /// find walkie talkie adv, para = &walkie_gap_data_t
    WALKIE_GAP_FIND_DEV,
    /// periodic active create, para = &actv_idx
    WALKIE_GAP_PER_ACTV_CREATE,
    /// periodic sync established, para = &actv_idx
    WALKIE_GAP_PER_SYNC_EST,
    /// periodic sync LOST, para = &actv_idx
    WALKIE_GAP_PER_SYNC_LOST,
    /// periodic sync STOP, para = &actv_idx
    WALKIE_GAP_PER_SYNC_STOPED,
    /// receive start data packet, para = &actv_idx
    WALKIE_GAP_START_DATA,
    /// receive audio data packet, para = &walkie_gap_data_t
    WALKIE_GAP_AUDIO_DATA,

    ///  receive end data packet, para = &actv_idx
    WALKIE_GAP_END_DATA,
    /// big info report
    WALKIE_GAP_BIG_INFO_REPORT,
    ///
    WALKIE_BG_SYNC_STATUS_ESTABLISHED,
    /// Synchronization has failed
    WALKIE_BG_SYNC_STATUS_FAILED,
    /// Synchronization establishment has been cancelled
    WALKIE_BG_SYNC_STATUS_CANCELLED,
    /// Synchronization has been lost
    WALKIE_BG_SYNC_STATUS_LOST,
    // BIS stop sync by api
    WALKIE_BG_SYNC_STATUS_TERMINATE,
    /// RX ISO datapth setup complete
    WALKIE_BG_RX_DP_SETUP,
    ///
    WALKIE_GAP_ROUTE_DATA,
    //
    WALKIE_GAP_CUSTOM_DATA,
    //
    WALKIE_GAP_STOP_ALL_SYNC,
    //
    WALKIE_GAP_WAIT_WRITE_WL,
    //
    WALKIE_DIRECT_ROUTE_EST,
    //conflict cb
    WALKIE_CONFLICT_EVENT,
    //
    WALKIE_GAP_MUTE_DATA,
} WALKIE_BLE_GAP_EVENT_E;

enum walkie_iap_dp_direction
{
    /// Input (Host to Controller)
    WALKIE_IAP_DP_DIRECTION_INPUT = 0,
    /// Output (Controller to Host)
    WALKIE_IAP_DP_DIRECTION_OUTPUT,

    WALKIE_IAP_DP_INVAILD_DIRECTION =0xFF,
};

typedef void (*walkie_ble_gap_event_cb)(WALKIE_BLE_GAP_EVENT_E event, void *para);

typedef struct
{
    uint8_t addr[6];
    int8_t  strength;
    uint8_t quality;
    uint8_t actv_idx;
    uint8_t update_count;
} walkie_gap_device_quality_strength_t;


typedef struct
{
    /// device id
    uint8_t actv_idx;
    /// rssi
    int8_t rssi;
    /// only WALKIE_GAP_DATA_DEV_INFO data type used
    uint8_t *addr;
    // packet number
    uint8_t pacet_num;
    ///
    uint8_t spking_user_bitmap;
    /// audio data_length
    uint8_t data_len;
    /// audio data
    uint8_t *data;
    //
    uint8_t audio_src_id;
    //
    uint8_t reporting_rate;
    //
    uint8_t first_frame_rt;
#ifdef WT_ROUTE_ENABLE
    uint8_t res;

    uint16_t route_dest;

    uint16_t group_id;

    uint8_t ctrl_header;

    uint8_t hop;
#endif
} walkie_gap_data_t;

typedef struct walkie_bdaddr
{
    /// BD Address of device
    uint8_t addr[6];
    /// Address type of the device 0=public/1=private random
    uint8_t addr_type;
} walkie_bdaddr_t;

typedef struct
{
    uint8_t  opcode;
    uint8_t  per_adv_hdl;
    /// Used to identify the periodic advertising set (Range 0x0000-0x0EFF)
    uint16_t sync_hdl;
} hci_dbg_walkie_talkie_conflict_evt;

typedef struct
{
    uint8_t actv_idx;
    uint8_t conflict_event_count;
} walkie_talkie_conflict_t;

typedef struct
{
    uint8_t     actv_idx;
    uint16_t    interval_min;
    uint16_t    interval_max;
    uint8_t     max_mtu_size;
}walkie_gap_adaptive_param_t;

const uint8_t* walkie_get_local_ble_addr();

void walkie_ble_gap_init(WALKIE_ADV_TYPE_E adv_type, walkie_ble_gap_event_cb event_cb);
void walkie_ble_gap_deinit(void);

int  walkie_add_device_to_list(const walkie_bdaddr_t *bdaddr, uint8_t size);
void walkie_clear_device_list();

//full duplex mode need set defult device info data
void walkie_adv_start(uint8_t *def_dev_info_data, uint8_t data_len);
void walkie_adv_stop(void);
void walkie_set_adv_restart_flag(bool flag);

void walkie_update_adv_prim_cfg(uint32_t adv_intv_min,uint32_t adv_intv_max);
void walkie_update_adv_period_cfg(uint16_t interval_min,uint16_t interval_max);
void walkie_send_data(WALKIE_DATA_TYPE_E packet_type,uint8_t *p_data, uint16_t data_len);

void walkie_scan_start();
void walkie_scan_stop();
void walkie_update_scan_param_1m(uint16_t scan_intv,uint16_t scan_wd);

bool walkie_per_sync_start(const uint8_t *addr);
void walkie_per_sync_stop(uint8_t actv_idx);

void walkie_set_audio_streaming_adv_type(WALKIE_ADV_TYPE_E adv_type);
WALKIE_ADV_TYPE_E walkie_get_audio_streaming_adv_type();

void walkie_set_scan_rssi(int8_t rssi);
void walkie_set_scan_type(uint8_t type);
void walkie_stop_pa(uint8_t actv_idx);
void walkie_write_per_rssi(uint8_t actv_idx, int8_t rssi);
void walkie_adv_start_type(WALKIE_DATA_TYPE_E type, uint8_t *def_dev_info_data, uint8_t data_len);
bool walkie_get_scan_status();
uint8_t walkie_get_current_per_interval();
bool walkie_get_adv_status();
void walkie_set_adv_coded_params(int coded, int per_interval, int ext_interval);
void walkie_ble_gap_reinit(void);
void walkie_ble_gap_del_link(WALKIE_GAP_STATUS flag);
void walkie_statistics_report_rate(void (*walkie_update_rate_handler)(void *para));
uint8_t walkie_gapm_get_device_quality_strength_info(WALKIE_GAP_ADV_RSSI_TYPE type, uint16_t exp_seq,
                                    walkie_gap_device_quality_strength_t *get_info);
void walkie_per_sync_status_check(void);
void walkie_select_optimal_adv_activity(const walkie_gap_adaptive_param_t *param);

#ifdef __cplusplus
}
#endif

#endif /*_WALKIE_TALKIE_BLE_GAP_H__*/
