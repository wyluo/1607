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

#ifndef __SPEAKER_COMMON_DEFINE_H__
#define __SPEAKER_COMMON_DEFINE_H__

#include <stdint.h>
#include "cmsis_os.h"
#include "hal_timer.h"
#include "speaker_adv_handle.h"

typedef enum
{
    SPEAKER_PRODUCT_TYPE_BOARD_BASE = 0,
    //High 16 bits distinguish manufacturers, low 16 bits distinguish product types, for reference only
    SPEAKER_PRODUCT_TYPE_SY_BASE = 0x00010000,
    SPEAKER_PRODUCT_TYPE_HM_BASE = 0x00020000,
    SPEAKER_PRODUCT_TYPE_XM_BASE = 0x00030000,
    SPEAKER_PRODUCT_TYPE_OP_BASE = 0x00040000,
    SPEAKER_PRODUCT_TYPE_MAX_NUM = SPEAKER_PRODUCT_TYPE_OP_BASE,
} SPEAKER_PRODUCT_TYPE_E;

typedef  uint8_t   SPEAKER_EVENT_TYPE;

typedef enum
{
    SPEAKER_UI_IDLE = 0,
    SPEAKER_UI_W4_BT_ENABLE,
    SPEAKER_UI_W4_BT_DISABLE,
    SPEAKER_UI_W4_BT_DISCONNECT_ALL,
    SPEAKER_UI_W4_TWS_DISCONNECT,
    SPEAKER_UI_W4_TWS_CONNECT,
    SPEAKER_UI_W4_ENTER_PAIRING,
    SPEAKER_UI_W4_CLEAR_PAIRING,
    SPEAKER_UI_W4_DISCOVERY,
    SPEAKER_UI_W4_TWS_FORMATION,
    SPEAKER_UI_W4_TWS_PREHANDLE,
    SPEAKER_UI_W4_MOBILE_CONNECTED,
    SPEAKER_UI_W4_MOBILE_DISCONNECTED,
    SPEAKER_UI_W4_ENTER_FREEMAN,
    SPEAKER_UI_W4_ENTER_BIS,
    SPEAKER_UI_W4_ALL_DEVICE_READY,
    SPEAKER_UI_W4_ENTER_TWS_MODE,
    SPEAKER_UI_W4_SM_STOP,
    SPEAKER_UI_W4_END = SPEAKER_UI_W4_SM_STOP,
} SPEAKER_UI_STATE_E;

//Mapping to speaker ui state
typedef enum
{
    SPEAKER_ACTION_IDLE = 0,
    SPEAKER_ACTION_BT_ENABLE_EVENT,
    SPEAKER_ACTION_BT_DISABLE_EVENT,
    SPEAKER_ACTION_BT_DISCONNECT_ALL,
    SPEAKER_ACTION_TWS_DISCONNECTED,
    SPEAKER_ACTION_TWS_CONNECTE_SIG,
    SPEAKER_ACTION_BT_ENTERPAIRING_EVENT,
    SPEAKER_ACTION_BT_CLEAR_PAIRING_EVENT,
    SPEAKER_ACTION_SHARE_DISCOVERY,
    SPEAKER_ACTION_TWS_FORMATION,
    SPEAKER_ACTION_TWS_PREHANDLE,
    SPEAKER_ACTION_MOBILE_CONNECTED,
    SPEAKER_ACTION_MOBILE_DISCONNECTED,
    SPEAKER_ACTION_ENTER_FREEMAN,
    SPEAKER_ACTION_ENTER_BIS,
    SPEAKER_ACTION_W4_ALL_DEVICE_READY,
    SPEAKER_ACTION_W4_ENTER_TWS_MODE,
    SPEAKER_ACTION_SM_STOP,
    SPEAKER_ACTION_END= SPEAKER_ACTION_SM_STOP,
} SPEAKER_ACTION_E;

typedef enum {
    SPEAKER_UI_NONE_EVENT = 0,
    SPEAKER_UI_OPEN_EVENT,
    SPEAKER_UI_CLOSE_EVENT,
    SPEAKER_UI_CLEAR_PAIRING_EVENT,
    SPEAKER_UI_ENTER_PAIRING_EVENT,
    SPEAKER_UI_FREEMAN2TWS_EVENT,
    SPEAKER_UI_FREEMAN2BIS_EVENT,
    SPEAKER_UI_FREEMAN2SHARE_EVENT,
    SPEAKER_UI_TWS2FREEMAN_EVENT,
    SPEAKER_UI_TWS2BIS_EVENT,
    SPEAKER_UI_BIS2FREEMAN_EVENT,
    SPEAKER_UI_BIS2TWS_EVENT,
    SPEAKER_UI_NORMAL_TO_WT_EVENT,
    SPEAKER_UI_FACTORY_RESET_EVENT,
    SPEAKER_UI_EVENT_END = SPEAKER_UI_FACTORY_RESET_EVENT,
    SPEAKER_CUSTOM_BT_LONG_PRESS_EVENT,
    SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT,
    SPEAKER_CUSTOM_CIRCLE_DOUBLE_CLICK_EVENT,
    SPEAKER_CUSTOM_VOLUME_UP_EVENT,
    SPEAKER_CUSTOM_VOLUME_DOWN_EVENT,
    SPEAKER_CUSTOM_CONTROL_MEDIA_FORWARD_EVENT,
    SPEAKER_CUSTOM_CONTROL_MEDIA_BACKWARD_EVENT,
    SPEAKER_CUSTOM_EVENT_END = SPEAKER_CUSTOM_CONTROL_MEDIA_BACKWARD_EVENT,
} SPEAKER_UI_TYPE_E;

typedef enum
{
    SPEAKER_UI_NO_ERROR = 0,
    SPEAKER_UI_RSP_TIMEOUT,
    SPEAKER_UI_NOT_ACCEPT,
    SPEAKER_UI_CONNECT_FAILED_PAGE_TIMEOUT,
    SPEAKER_UI_CONNECT_FAILED,
    SPEAKER_UI_STATUS_ERROR,
    SPEAKER_UI_CONNECTION_TIMEOUT,
    SPEAKER_UI_CUSTOM_END,
    SPEAKER_UI_EARLY_END,
} SPEAKER_UI_ERROR_E;

typedef enum {
    SPEAKER_BT_READY_MODE = 0,
    SPEAKER_BT_FREEMAN_MODE,
    SPEAKER_BT_TWS_MODE,
    SPEAKER_BT_BIS_MODE,
    SPEAKER_BT_FREEMAN2TWS_MODE,
    SPEAKER_BT_FREEMAN2BIS_MODE,
    SPEAKER_BT_FREEMAN2SHARE_MODE,
    SPEAKER_BT_TWS2FREEMAN_MODE,
    SPEAKER_BT_TWS2BIS_MODE,
    SPEAKER_BT_BIS2FREEMAN_MODE,
    SPEAKER_BT_BIS2TWS_MODE,
    SPEAKER_BT_MODE_END,
} SPEAKER_BT_MODE_TYPE_E;

typedef enum {
    SPEAKER_SHOUTED_STATE = 0,
    SPEAKER_SHOUTING_STATE,
    SPEAKER_OPENING_STATE,
    SPEAKER_OPENED_STATE,
} SPEAKER_ONOFF_STATUS_TYPE_E;

typedef enum {
    SPEAKER_ACL_DISCONNECTED = 0,
    SPEAKER_ACL_DISCONNECTING,
    SPEAKER_ACL_CONNECTING,
    SPEAKER_ACL_CONNECTED,
    SPEAKER_ACL_PROFILES_CONNECTED,
    SPEAKER_IBRT_ACL_DISCONNECTED,
    SPEAKER_IBRT_ACL_CONNECTED,
} SPEAKER_ACL_STATUS_TYPE_E;

typedef enum {
    SPEAKER_IBRT_CONN_ROLE_IDLE = 0,
    SPEAKER_IBRT_CONN_ROLE_SWAP_INITIATED,
    SPEAKER_IBRT_CONN_ROLE_SWAP_COMPLETE,
} SPEAKER_ROLE_CHANGE_STATUS_TYPE_E;

typedef enum {
    SPEAKER_AUDIO_IDLE = 0,
    SPEAKER_AUDIO_BT_A2DP,
    SPEAKER_AUDIO_WIFI_MUSIC,
    SPEAKER_AUDIO_CALLING,
} SPEAKER_AUDIO_STATUS_TYPE_E;

typedef enum {
    SPEAKER_WIFI_AIRPLAY_DISCONNECTED = 0,
    SPEAKER_WIFI_AIRPLAY_CONNECTED,
    SPEAKER_WIFI_AIRPLAY_STREAM_STARTED,
    SPEAKER_WIFI_AIRPLAY_STREAM_CLOSE,
} SPEAKER_WIFI_AIRPLAY_STATUS_TYPE_E;

typedef enum {
    SPEAKER_BT_A2DP_DISCONNECTED = 0,
    SPEAKER_BT_A2DP_CONNECTED,
    SPEAKER_BT_A2DP_STREAM_STARTED,
    SPEAKER_BT_A2DP_STREAM_CLOSE,
} SPEAKER_BT_A2DP_STATUS_TYPE_E;

typedef enum {
    SPEAKER_BT_HFP_DISCONNECTED = 0,
    SPEAKER_BT_HFP_CONNECTED,
    SPEAKER_BT_HFP_INCOMING_CALL,
    SPEAKER_BT_HFP_OUTGOING_CALL,
    SPEAKER_BT_HFP_CALLNG,
} SPEAKER_BT_HFP_STATUS_TYPE_E;

typedef enum {
    SPEAKER_BT_SCO_DISCONNECTED = 0,
    SPEAKER_BT_SCO_CONNECTED,
} SPEAKER_BT_SCO_STATUS_TYPE_E;

typedef enum {
    SPEAKER_EXIT_BIS_MODE = 0,
    SPEAKER_ENTER_BIS_IDLE,
    SPEAKER_BIS_STAREMING,
} SPEAKER_BIS_STATUS_TYPE_E;

typedef enum {
    SPEAKER_ROLE_MASTER = 0,
    SPEAKER_ROLE_SLAVE,
    SPEAKER_ROLE_UNKNOW,
} SPEAKER_ROLE_E;

typedef enum
{
    SPEAKER_TIMER_UI_EVENT                 = 0,
    SPEAKER_TIMER_BT_A2DP_STREAMING        = (1 << 0),
    SPEAKER_TIMER_BT_HFP_CALL              = (1 << 1),
    SPEAKER_TIMER_WIFI_STREAMING           = (1 << 8),
    SPEAKER_TIMER_AUX_STREAMING            = (1 << 9),
    SPEAKER_TIMER_WT_STREAMING             = (1 << 10),
    SPEAKER_TIMER_BIS_MODE_STREAMING       = (1 << 11),
    SPEAKER_TIMER_BIS_STREAMING            = (1 << 12),
}SPEAKER_CHECK_TIMER_EVENT_E;

typedef enum
{
    SPEAKER_NORMAL_MODE = 0,
    SPEAKER_WT_MODE,
} SPEAKER_BT_BUSINESS_MODE_E;

typedef enum
{
    SPEAKER_SHARE_MODE_ONLY_SUPPORT_TWS = 0,
    SPEAKER_SHARE_MODE_ONLY_SUPPORT_BIS,
    SPEAKER_SHARE_MODE_SUPPORT_BIS_AND_TWS,
} SPEAKER_SHARE_MODE_SUPPORT_E;

typedef enum {
    SPEAKER_EXIT_REASON_NORMAL = 0,
    SPEAKER_EXIT_REASON_SCO_CONNECTED,
} SPEAKER_EXIT_BIS_E;

typedef enum
{
    SPEAKER_BIS_TRAN_ROLE_UNKNOWN = 0,
    SPEAKER_BIS_TRAN_ROLE_SRC,
    SPEAKER_BIS_TRAN_ROLE_SINK,
} SPEAKER_BIS_TRAN_ROLE_E;

typedef enum
{
    SPEAKER_AUDIO_PCM_INPUT_UNKNOWN = 0,
    SPEAKER_AUDIO_PCM_INPUT_LINEIN,
    SPEAKER_AUDIO_PCM_INPUT_WIFI,
    SPEAKER_AUDIO_PCM_INPUT_USB,
    SPEAKER_AUDIO_PCM_INPUT_BT,
    SPEAKER_AUDIO_PCM_INPUT_SMF,
    SPEAKER_AUDIO_PCM_INPUT_MAX,
} SPEAKER_INPUT_AUDIO_E;

#define  DEVICE_TYPE_NONE                                          (0)
#define  BT_DEVICE_TYPE                                            (1)
#define  WIFI_DEVICE_TYPE                                          (2)
#define  AUDIO_DEVICE_TYPE_UNKNOW                                  (0xff)
#define  BT_AND_WIFI_DEVICE_TYPE                                   (BT_DEVICE_TYPE|WIFI_DEVICE_TYPE)
#define  SPEAK_BT_GENERAL_ACCESSIBLE                               (0x03)    /* General discoverable and connectable */

#define  BT_REMOTE_DEVICE_ID0                                      (0)
#define  BT_REMOTE_DEVICE_ID1                                      (1)
#define  BT_DEVICE_ID_UNKNOWN                                      (0xff)

#define  SPEAKER_IS_BT_DEVICE(type)                                (type & BT_DEVICE_TYPE)
#define  SPEAKER_IS_WIFI_DEVICE(type)                              (type & WIFI_DEVICE_TYPE)
#define  SPEAKER_IS_BT_AND_WIFI_DEVICE(type)                       (type == BT_AND_WIFI_DEVICE_TYPE)
#define  SPEAKER_ONLY_IS_WIFI_DEVICE(type)                         (type == WIFI_DEVICE_TYPE)

#define  SPEAKER_WAIT_SHUTDOWN_TIMEOUT                             (600000)//ms

#define  SPEAKER_EVENT_Q_LENGTH                                    (20)

#define SPEAKER_ENTER_TWS_MODE_RECONNECT_TWS_MAX_TIMES             (3)
#define SPEAKERS_RECONNECT_MOBILE_MAX_TIMES                        (2)
typedef struct
{
    SPEAKER_UI_TYPE_E  speaker_event_q[SPEAKER_EVENT_Q_LENGTH];
    uint8_t         front;
    uint8_t         rear;
} speaker_event_manager_t;

typedef struct {
    uint8_t addr[6];
} device_addr_t;

struct app_speaker_tws_info_t {
    device_addr_t twsaddr;
    device_addr_t slave_addr;
    SPEAKER_ROLE_E role;
    SPEAKER_ACL_STATUS_TYPE_E connect_status;
    uint8_t tws_reconnect_cnt;
};

struct app_speaker_bt_remote_info_t {
    bool is_used;
    device_addr_t remote_addr;
    SPEAKER_ACL_STATUS_TYPE_E bt_acl_state;
    SPEAKER_ACL_STATUS_TYPE_E ibrt_acl_state;
    SPEAKER_ACL_STATUS_TYPE_E bredr_acl_state;
    SPEAKER_BT_A2DP_STATUS_TYPE_E a2dp_state;
    uint8_t a2dp_vol;
    SPEAKER_BT_HFP_STATUS_TYPE_E hfp_state;
    SPEAKER_BT_SCO_STATUS_TYPE_E sco_state;
    uint8_t hfp_vol;
};

struct app_speaker_bt_device_info_t {
    SPEAKER_BT_MODE_TYPE_E mode_type;
    SPEAKER_BT_MODE_TYPE_E ready_mode_type;
    app_speaker_tws_info_t tws_info;
    uint8_t active_device_id;
    uint8_t access_mode;
    uint8_t reconnect_cnt;
    uint8_t name_len;
    uint8_t device_name[SPEAKER_NAME_MAX_LEN];
    app_speaker_bt_remote_info_t remote_info[BT_REMOTE_DEVICE_NUM];
};

struct app_speaker_wifi_device_info_t {
    uint8_t acl_state;
    uint8_t profile_state;
};

struct app_speaker_audio_input_info_t {
    uint8_t use_audio_type;
};

struct app_speaker_ctrl_t {
    uint8_t onoff_status;                                         //Do shutdown and standby state management
    uint8_t business_device_type;                                 //Distinguish between BT devices and WIFI device business types
    uint8_t business_mode;                                        //Record the device type of the current business
    uint8_t bt_business_mode;                                     //Record bt business type:walkie talkie mode, normal bt mode
    bool    aux_in;                                               //linein or usb input

    bool sm_running;
    SPEAKER_UI_STATE_E super_state;
    SPEAKER_UI_STATE_E sub_btsuper_state;
    SPEAKER_UI_STATE_E sub_wifisuper_state;
    SPEAKER_UI_STATE_E wait_state;
    SPEAKER_EVENT_TYPE active_event;
    speaker_event_manager_t event_q_manager;
    bool tws_connect_fail_enter_freeman;
    uint8_t config_share_mode_support_type;
    bool config_open_reset_freeman_mode;
    bool config_idle_check_timer_enable;
    bool config_bis_sink_stream_disconnect_mobile;
    osTimerId_t speaker_timer;
    bool speaker_timer_start;
    uint16_t speaker_timer_status;
    app_speaker_bt_device_info_t bt_device_info;
    app_speaker_wifi_device_info_t wifi_device_info;
    uint32_t sys_boot_rtc_time;
    bool hfp_pending_event;
    app_speaker_audio_input_info_t audio_input_info;
};

struct app_speaker_sync_event_t
{
    uint8_t opcode;
    uint8_t data_len;
    SPEAKER_EVENT_TYPE event;
};
#endif

