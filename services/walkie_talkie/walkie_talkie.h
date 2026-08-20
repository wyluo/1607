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

#ifndef __WALKIE_TALKIE_H__
#define __WALKIE_TALKIE_H__
#include "walkie_talkie_ble_gap.h"

#ifndef __ARRAY_EMPTY
#define __ARRAY_EMPTY  0
#endif

#define WT_GAP_UNIT_TEST                       0

typedef enum
{
    AUDIO_STREAMING_START,
    AUDIO_STREAMING_STOP,
    PA_SYNC_ESTB,
    PA_SYNC_LOSS,
    BLE_GAP_INIT_DONE,
    NET_BUILDING,
    NET_COMPLETE,
    NET_QUIT,
    WHITE_COMPLETE,
    NOTIFY_OTHER_DEV,
    AUDIO_ALLOW_SPKING,          // 10
    AUDIO_NOT_ALLOW_SPKING,
    WT_SRV_DESTORY_CMP,
} WALKIE_TAKIE_SRV_EVENT_T;

typedef enum
{
    WT_NETWORK_ID,
    WT_OTHER_DEV_INFO,
    WT_CUSTOM_DATA,
    WT_GROUP_ID,
} WT_APP_EVENT_E;

typedef enum
{
    WT_DEV_ONLINE,
    WT_DEV_LOSS,
} WT_DEV_ONLINE_STATE;

typedef enum
{
    WT_GROUP_LEAD,
    WT_GROUP_EQUALITY,
} WT_GROUP_TYPE;

typedef struct
{
    uint8_t  addr[6];
} WT_MEMBER_T;

typedef enum
{
    WT_NOT_LINK,
    WT_NOT_LINK_SELF,
    WT_DIRECT_LINK,
    WT_INDIRECT_LINK,
} WT_APP_LINK_STATE_E;


typedef enum
{
    WT_BUILD_EVT,
    WT_KEY_BUILD_EVT,
    WT_CONFIRM_EVT,
    WT_CUSTOM_DATA_EA_EVT,
    WT_ROUTE_EVT,
    WT_SPEAKER_BIT_MAP_EVT,
    WT_CONTROL_HEADER_EVT,
    WT_GROUP_MEMBER_EVT,
    WT_CAN_DIRECTLY_DEV,
    WT_CHANGE_ALL_EVT,
    WT_NONE_EVT = 0xff,
} WT_NETWORK_EVENT;

typedef struct
{
    uint8_t data_len;
    union
    {
        struct   //WT_NETWORK_ID notify network change
        {
            uint8_t reason;
            uint32_t network_id;
            uint8_t leader_address[6];
            uint8_t result;// 0 is success, other is failure
            uint8_t white_list_len;
            uint8_t *white_list;
            uint8_t *supplement_data;
            uint8_t supplement_data_len;
        };

        struct // WT_OTHER_DEV_STATUS
        {
            WT_DEV_ONLINE_STATE other_dev_status;
            uint8_t other_dev_addr[6];
            uint8_t short_addr;
        };

        struct //WT_CUSTOM_DATA
        {
            uint32_t custom_data_network_id;
            uint16_t custom_data_group_id;
            uint8_t custom_data_len;
            uint8_t *custom_data;
        };

        struct  // WT_GROUP_ID
        {
            uint16_t group_id;
            WT_GROUP_TYPE group_type;
            WT_MEMBER_T *member_arr;
            uint8_t member_count;
            uint16_t group_ver;
        };
    };
} WT_NOTIFY_CUSTOM_DATA;

typedef struct
{
    uint8_t short_addr;
    uint8_t link_status; //WT_APP_LINK_STATE_E
    uint8_t quality;
    int8_t  strength;
    uint8_t frame_rate;
    const uint8_t *addr;
}walkie_talkie_dev_quality_strength_t;

typedef struct
{
    uint8_t wt_add_path_bottom;
    uint8_t wt_add_path_top;
    uint8_t wt_add_path_count;
}walkie_talkie_add_path_t;

#define WALKIE_TALKIE_HALF_DUPLEX_MODE         (0)
#define WALKIE_TALKIE_FULL_DUPLEX_MODE         (1)

#define WALKIE_CTRL_DEBUG_ENABLE 0
#define WT_CTRL_GROUP_BIT 0x01
#define WT_CTRL_ROUTE_BIT 0x02
//#define WT_CTRL_AUDIO_SN_BIT 0x04
#define WT_CTRL_PUBLIC_BIT 0x08
#define WALKIE_INVALID_STRENGTH (-128)

typedef int(*walkie_talkie_evt_cbs)(WALKIE_TAKIE_SRV_EVENT_T event,uint8_t device_id,uint8_t *data);

typedef void (*WT_APP_EVENT_HANDLER_T)(WT_APP_EVENT_E event, uint8_t* param_ptr);

typedef void (*WT_LINK_STATUS_REPORT_HANDLER_T)(uint8_t dev_count, walkie_talkie_dev_quality_strength_t *param);

void wakie_talke_register_event_call_back(walkie_talkie_evt_cbs cbs);

void walkie_talkie_srv_init(const walkie_bdaddr_t *filter_addr_list,uint8_t list_size,uint8_t work_mode, const char* product_id);

void walkie_talkie_srv_deinit(void);

void walkie_talkie_srv_reinit(void);

void walkie_talkie_start_capture();

void walkie_talkie_stop_capture();

void walkie_talkie_start_recv_data();

void walkie_talkie_stop_recv_data();

void walkie_talkie_set_full_dup_adv_type(WALKIE_ADV_TYPE_E adv_type);

WALKIE_ADV_TYPE_E walkie_talkie_get_full_dup_adv_type();

void walkie_talkie_volume_down(void);

void walkie_talkie_volume_up(void);

uint8_t walkie_talkie_volume_get(void);

uint8_t walkie_talkie_get_neighbor_count();

uint8_t walkie_fill_audio_header(uint8_t *buff, uint8_t *p_data, uint16_t *data_len,
    uint8_t src_addr, uint8_t* dst_addr, uint8_t dst_len, uint8_t first_frame_ft);

uint8_t walkie_talkie_curr_speaking_user_count();

void wakie_talkie_set_speaking_status(bool status);

bool walkie_talkie_get_speaking_status();

void walkie_talkie_notify_allow_speaking_status(bool status);

void walkie_talkie_send_data(WALKIE_DATA_TYPE_E packet_type,uint8_t *p_data, uint16_t data_len, uint8_t evt);

void walkie_talkie_set_recv_audio(bool status);

void walkie_set_send_confirm_info(bool status);

void walkie_talkie_set_update_info(bool status, uint8_t evt);

void walkie_set_filter_list(uint8_t short_addr, bool flag);

void wt_notify_custom_event_cb(WT_APP_EVENT_E event, uint8_t* param_ptr);

void wt_register_link_status_report_hanlder(WT_LINK_STATUS_REPORT_HANDLER_T func);

void wt_register_event_hanlder(WT_APP_EVENT_HANDLER_T func);

int8_t wt_EA_send_customer_data( uint32_t network_id, uint16_t group_id, uint8_t *data, uint8_t data_len);

int8_t wt_PA_send_customer_data( uint32_t network_id, uint16_t group_id, uint8_t *data, uint8_t data_len);

void walkie_talkie_set_link_map_all();

void walkie_set_siganl_strength_window_top(int8_t value);

void walkie_set_siganl_strength_window_bottom(int8_t value);

void walkie_set_siganl_below_count(uint8_t value);

void walkie_config_active_link_logic(bool is_enable);

void walkie_start_adaptive_audio_parameter(int bitrate, int duration, uint8_t burst_num, uint8_t flush_timeout);

void walkie_start_adaptive_ble_parameter(const walkie_gap_adaptive_param_t *param);

void walkie_talkie_set_add_path_buttom(walkie_talkie_add_path_t *para);

uint8_t walkie_change_all_status(uint8_t status);

uint8_t walkie_get_all_status(void);
#endif /* __WALKIE_TALKIE_H__ */
