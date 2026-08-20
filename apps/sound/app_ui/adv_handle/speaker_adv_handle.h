/***************************************************************************
 *
 * @copyright 2023-2030 BES.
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
 * @author bestechnic
 * @date 2023.06.15         v1.0
 *
 ****************************************************************************/

#ifndef __SPEAKER_ADV_HANDLE_H__
#define __SPEAKER_ADV_HANDLE_H__

#include <stdint.h>
#include "cmsis_os.h"
#include "hal_timer.h"
#include "SoundApi.h"

#define BT_REMOTE_DEVICE_NUM                                   (2)
#define TWS_SHARE_MODE_NEEDED_DEVICE_NUM                       (2)
#define SPEAKER_NAME_MAX_LEN                                   (32)

#define SPEAKER_SCAN_DEFAULT_WINDOWN_MS                        (100) //ms of unit 200  ori 100
#define SPEAKER_SCAN_FAST_WINDOWN_MS                           (190) //ms of unit 200  ori 100
#define SPEAKER_SCAN_INTERVAL_MS                               (200) //ms of unit 10   ori 200
#define SPEAKER_NOTIFY_ADV_TIME_MS                             (3000) //ms of unit 10   ori 200

#define SPEAKER_BLE_ADV_INTERVAL_DISCOVERY_TWS                 (30) //ms   ori 30
#define SPEAKER_BLE_ADV_TX_POWER                               (12)

#define ADV_DATA_MANUFACTURER_TYPE_ID                          (0xFF)
#define SPEAKER_SCAN_DEVICE_MAX_THRESHOLD                      (1)
#define SPEAKER_ALLOW_MIN_SCAN_RSSI                            (-60)

typedef enum
{
    SPEAKER_DISCOVERY_ADV = 0,
    SPEAKER_FORMATION_ADV,
    SPEAKER_PERHANDLE_ADV,
    SPEAKER_NOTIFY_MODE_ADV,
} SPEAKER_ADV_TYPE_E;

typedef enum {
    SPEAKER_SCAN_STATE_STOPPED = 0,
    SPEAKER_SCAN_STATE_STARTED,
} SPEAKER_SCAN_STATE_E;

typedef enum {
    SPEAKER_OP_IDLE = 0,
    SPEAKER_OP_SETUP_SHARE_REQ,
    SPEAKER_OP_SETUP_SHARE_TWS_CFM,
    SPEAKER_OP_SETUP_SHARE_BIS_CFM,
    SPEAKER_OP_SETUP_SHARE_PHD,
    SPEAKER_OP_NOTIFY_SHARE_MODE,
    SPEAKER_OP_EXIT_SHARE_REQ,
    SPEAKER_OP_EXIT_SHARE_CFM,
    SPEAKER_OP_END = SPEAKER_OP_EXIT_SHARE_CFM,
} SPEAKER_BLE_ADV_OP_E;

typedef enum {
    SPEAKER_SHARE_UNKOWN_MODE = 0,
    SPEAKER_SHARE_TWS_MODE,
    SPEAKER_SHARE_BIS_MODE,
} SPEAKER_SHARE_MODE_E;

typedef struct {
    uint8_t data[7];
} speaker_adv_head_t;

typedef struct
{
    uint8_t operation:          4;
    uint8_t speaker_role:         2;
    uint8_t share_mode:         2;
} __attribute__((packed)) speaker_tws_info_t;

typedef struct
{
    uint32_t product_type;
} __attribute__((packed)) speaker_product_info_t;

typedef struct
{
    uint16_t acl_state:         3;
    uint16_t a2dp_state:        3;
    uint16_t hfp_state:         3;
    uint16_t sco_state:         1;
    uint16_t reserved0:         2;
    uint16_t reserved1:         2;
    uint16_t reserved2:         2;
} __attribute__((packed)) speaker_share_bt_info_t;

typedef struct
{
    uint8_t acl_state:          4;
    uint8_t profile_state:      4;
} __attribute__((packed)) speaker_share_wifi_info_t;

typedef struct
{
    speaker_tws_info_t                    share_info;
    speaker_product_info_t                product_info;
    bt_bdaddr_t                           local_addr;
    speaker_share_bt_info_t               bt_remote_info[BT_REMOTE_DEVICE_NUM];
    speaker_share_wifi_info_t             wifi_status;
    uint32_t                              rtc_time;
    uint8_t                               crc_check;
} __attribute__((packed)) speaker_discover_adv_t;

typedef struct
{
    speaker_product_info_t                product_info;
    bt_bdaddr_t                           device_addr;
    speaker_share_bt_info_t               bt_remote_info[BT_REMOTE_DEVICE_NUM];
    speaker_share_wifi_info_t             wifi_status;
    uint32_t                              rtc_time;
} __attribute__((packed)) adv_scan_cache_info_t;

typedef struct
{
    bool                                  is_use;
    int8_t                                rssi_value;
    speaker_product_info_t                product_info;
    bt_bdaddr_t                           device_addr;
    speaker_share_bt_info_t               bt_remote_info[BT_REMOTE_DEVICE_NUM];
    speaker_share_wifi_info_t             wifi_status;
    uint32_t                              rtc_time;
    uint8_t                               scan_recv_cnt;
} __attribute__((packed)) speaker_scan_cache_table_t;

typedef struct
{
    uint8_t                           set_role;
    bt_bdaddr_t                       master_addr;
    bt_bdaddr_t                       slave_addr;
    uint8_t                           name_len;
    uint8_t                           device_name[SPEAKER_NAME_MAX_LEN];
}__attribute__((packed)) speaker_tws_config_info_t;

typedef struct
{
    speaker_tws_info_t                    share_info;
    speaker_product_info_t                product_info;
    bt_bdaddr_t                           local_addr;
    speaker_share_bt_info_t               bt_remote_info[BT_REMOTE_DEVICE_NUM];
    speaker_share_wifi_info_t             wifi_status;
    uint32_t                              rtc_time;
    speaker_tws_config_info_t             tws_config;
    uint8_t                               crc_check;
}__attribute__((packed)) speaker_tws_comfirm_adv_t;


typedef struct
{
    speaker_tws_info_t                  share_info;
    speaker_product_info_t              product_info;
    bt_bdaddr_t                         local_addr;
    speaker_share_bt_info_t             bt_remote_info[BT_REMOTE_DEVICE_NUM];
    speaker_share_wifi_info_t           wifi_status;
    uint32_t                            rtc_time;
    speaker_tws_config_info_t           tws_config;
    uint8_t                             crc_check;
}__attribute__((packed)) speaker_tws_perhandle_adv_t;

typedef struct
{
    uint8_t                             audio_status;
    uint8_t                             audio_device_type;
    uint8_t                             bt_acl_connected_num;
    bt_bdaddr_t                         device_addr;
    uint8_t                             wifi_acl_status;
    uint32_t                            rtc_time;
}__attribute__((packed)) speaker_device_status_info_t;

struct speaker_adv_handle_factory_info_t {
    bt_bdaddr_t device_addr;
    uint8_t name_len;
    uint8_t device_name[SPEAKER_NAME_MAX_LEN];
};

uint8_t speaker_adv_handle_get_tws_config_role(void);

void speaker_adv_handle_record_factory_info(void);

void speaker_adv_handle_register_adv_report(void);

void speaker_adv_handle_deregister_adv_report(void);

void speaker_adv_handle_reset_product_info(uint32_t product);

void speaker_adv_handle_init(void);

void speaker_adv_handle_start_init(void);

void speaker_adv_handle_stop_adv_timer(void);

void speaker_adv_handle_start_adv_timer(uint16_t time_ms);

void speaker_adv_handle_send_data_stop(void);

void speaker_adv_handle_scan_device_start(bool fast);

void speaker_adv_handle_scan_device_stop(void);

void speaker_adv_handle_ble_adv_start(SPEAKER_ADV_TYPE_E adv_type);

bool speaker_adv_handle_entry_bis_mode_need(void);

// bool speaker_adv_handle_reset_bis_mode_need(void);

void speaker_adv_handle_notify_nearby_devices(uint8_t mode, bool is_scan, bool need_start_timer);

void speaker_adv_handle_updata_scan_range(int8_t rssi);
#endif

