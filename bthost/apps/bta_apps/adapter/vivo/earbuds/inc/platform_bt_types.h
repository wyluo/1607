
/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __PLATFORM_BT_TYPES_H__
#define __PLATFORM_BT_TYPES_H__
#include "earbud_profiles_api.h"

#if defined(__cplusplus)
extern "C" {
#endif
/// 蓝牙标准推荐的三段式蓝牙地址
typedef struct {
    uint32_t lap;
    uint8_t  uap;
    uint16_t nap;
} custom_base_bt_std_addr_t;
///蓝牙地址数组，不区分大小端
typedef struct {
    uint8_t address[6];
} custom_base_bt_arr_addr_t;
/// 经典蓝牙的地址结构体，包含数组类型地址和类型
typedef struct {
    uint8_t addr[6];
    uint8_t   type;
} custom_bt_arry_addr_type_t;

typedef enum {
    CUSTOM_BT_PROTOCOL_A2DP = 0,
    CUSTOM_BT_PROTOCOL_HFP,
    CUSTOM_BT_PROTOCOL_AVRCP,
    CUSTOM_BT_PROTOCOL_RFCOMM
} custom_bt_protocol_t;
typedef struct {
    uint8_t acl_conn_reason;
    custom_base_bt_std_addr_t addr;
}custom_acl_conn_fail_t;
enum custom_hfp_error {
    CUSTOM_HFP_ERROR_AG_FAILURE                = 0,
    CUSTOM_HFP_ERROR_NO_CONNECTION_TO_PHONE    = 1,
    CUSTOM_HFP_ERROR_OPERATION_NOT_ALLOWED     = 3,
    CUSTOM_HFP_ERROR_OPERATION_NOT_SUPPORTED   = 4,
    CUSTOM_HFP_ERROR_PH_SIM_PIN_REQUIRED       = 5,
    CUSTOM_HFP_ERROR_SIM_NOT_INSERTED          = 10,
    CUSTOM_HFP_ERROR_SIM_PIN_REQUIRED          = 11,
    CUSTOM_HFP_ERROR_SIM_PUK_REQUIRED          = 12,
    CUSTOM_HFP_ERROR_SIM_FAILURE               = 13,
    CUSTOM_HFP_ERROR_SIM_BUSY                  = 14,
    CUSTOM_HFP_ERROR_INCORRECT_PASSWORD        = 16,
    custom_HFP_ERROR_SIM_PIN2_REQUIRED         = 17,
    CUSTOM_HFP_ERROR_SIM_PUK2_REQUIRED         = 18,
    CUSTOM_HFP_ERROR_MEMORY_FULL               = 20,
    CUSTOM_HFP_ERROR_INVALID_INDEX             = 21,
    CUSTOM_HFP_ERROR_MEMORY_FAILURE            = 23,
    CUSTOM_HFP_ERROR_TEXT_STRING_TOO_LONG      = 24,
    CUSTOM_HFP_ERROR_INVALID_CHARS_IN_TEXT_STRING  = 25,
    CUSTOM_HFP_ERROR_DIAL_STRING_TO_LONG           = 26,
    CUSTOM_HFP_ERROR_INVALID_CHARS_IN_DIAL_STRING  = 27,
    CUSTOM_HFP_ERROR_NO_NETWORK_SERVICE        = 30,
    CUSTOM_HFP_ERROR_NETWORK_TIMEOUT           = 31,
    CUSTOM_HFP_ERROR_NETWORK_NOT_ALLOWED       = 32,
};
typedef enum {
    CUSTOM_IBRT_PROFILE_A2DP_IDLE             = 0,
    CUSTOM_IBRT_PROFILE_A2DP_CODEC_CONFIGURED = 1,
    CUSTOM_IBRT_PROFILE_A2DP_OPEN             = 2,
    CUSTOM_IBRT_PROFILE_A2DP_STREAMING        = 3,
    CUSTOM_IBRT_PROFILE_A2DP_CLOSED           = 4,
}Custom_AppIbrtA2dpState;
//耳机hfp的状态枚举
typedef enum {
    CUSTOM_BASE_BT_HFP_SLC_DISCONNECTED                                = 0,
    CUSTOM_BASE_BT_HFP_SLC_OPEN                                        = 1,
    CUSTOM_BASE_BT_HFP_SCO_OPEN                                        = 2,
    CUSTOM_BASE_BT_HFP_SCO_CLOSED                                      = 3,
    CUSTOM_BASE_BT_HFP_SCO_RING_IND                                    = 4,
    CUSTOM_BASE_BT_HFP_CALL_IND                                        = 5,
    CUSTOM_BASE_BT_HFP_CALLSETUP_IND                                   = 6,
    CUSTOM_BASE_BT_HFP_CALLHELD_IND                                    = 7,
    CUSTOM_BASE_BT_HFP_CIEV_SERVICE_IND                                = 8,
    CUSTOM_BASE_BT_HFP_CIEV_SIGNAL_IND                                 = 9,
    CUSTOM_BASE_BT_HFP_CIEV_ROAM_IND                                   = 10,
    CUSTOM_BASE_BT_HFP_CIEV_BATTCHG_IND                                = 11,
    CUSTOM_BASE_BT_HFP_SPK_VOLUME_IND                                  = 12,
    CUSTOM_BASE_BT_HFP_MIC_VOLUME_IND                                  = 13,
    CUSTOM_BASE_BT_HFP_IN_BAND_RING_IND                                = 14,
    CUSTOM_BASE_BT_HFP_VR_STATE_IND                                    = 15,
    CUSTOMO_BASE_BT_HFP_AT_CMD_COMPLETE                                = 16,
    CUSTOM_BASE_BT_HFP_AT_CURRENT_CALL_STATE                           = 17,
    CUSTOM_BASE_BT_HFP_RFCOMM_CONNECTED                                =18,
} custom_base_bt_hfp_state;
// vivo os定义的Avrcp playing status, 严禁修改
typedef enum
{
    CUSTOM_BASE_AVRCP_PLYING_STATUS_IDLE   = 0,
    CUSTOM_BASE_AVRCP_PLYING_STATUS_PLAY   = 1,
    CUSTOM_BASE_AVRCP_PLYING_STATUS_PAUSE  = 2,
    CUSTOM_BASE_AVRCP_PLYING_STATUS_STOP   = 3,
} custom_base_bt_avrcp_play_status_e;
//vivo os定义的HCI 连接结果的枚举,严禁修改
typedef enum
{
    CUSTOM_BASE_BT_HCI_SUCCESS                                        = 0,
    CUSTOM_BASE_BT_HCI_ERR_ILLEGAL_COMMAND                            = 1,
    CUSTOM_BASE_BT_HCI_ERR_NO_CONNECTION                              = 2,
    CUSTOM_BASE_BT_HCI_ERR_HARDWARE_FAIL                              = 3,
    CUSTOM_BASE_BT_HCI_ERR_PAGE_TIMEOUT                               = 4,
    CUSTOM_BASE_BT_HCI_ERR_AUTH_FAIL                                  = 5,
    CUSTOM_BASE_BT_HCI_ERR_KEY_MISSING                                = 6,
    CUSTOM_BASE_BT_HCI_ERR_MEMORY_FULL                                = 7,
    CUSTOM_BASE_BT_HCI_ERR_CONN_TIMEOUT                               = 8,
    CUSTOM_BASE_BT_HCI_ERR_MAX_NR_OF_CONNS                            = 9,
    CUSTOM_BASE_BT_HCI_ERR_MAX_NR_OF_SCO                              = 10,
    CUSTOM_BASE_BT_HCI_ERR_MAX_NR_OF_ACL                              = 11,
    CUSTOM_BASE_BT_HCI_ERR_COMMAND_DISALLOWED                         = 12,
    CUSTOM_BASE_BT_HCI_ERR_REJ_BY_REMOTE_NO_RES                       = 13,
    CUSTOM_BASE_BT_HCI_ERR_REJ_BY_REMOTE_SEC                          = 14,
    CUSTOM_BASE_BT_HCI_ERR_REJ_BY_REMOTE_PERS                         = 15,
    CUSTOM_BASE_BT_HCI_ERR_HOST_TIMEOUT                               = 16,
    CUSTOM_BASE_BT_HCI_ERR_UNSUPPORTED_FEATURE                        = 17,
    CUSTOM_BASE_BT_HCI_ERR_ILLEGAL_FORMAT                             = 18,
    CUSTOM_BASE_BT_HCI_ERR_OETC_USER                                  = 19,
    CUSTOM_BASE_BT_HCI_ERR_OETC_LOW_RESOURCE                          = 20,
    CUSTOM_BASE_BT_HCI_ERR_OETC_POWERING_OFF                          = 21,
    CUSTOM_BASE_BT_HCI_ERR_CONN_TERM_LOCAL_HOST                       = 22,
    CUSTOM_BASE_BT_HCI_ERR_AUTH_REPEATED                              = 23,
    CUSTOM_BASE_BT_HCI_ERR_PAIRING_NOT_ALLOWED                        = 24,
    CUSTOM_BASE_BT_HCI_ERR_UNKNOWN_LMP_PDU                            = 25,
    CUSTOM_BASE_BT_HCI_ERR_UNSUPPORTED_REM_FEATURE                    = 26,
    CUSTOM_BASE_BT_HCI_ERR_SCO_OFFSET_REJECTED                        = 27,
    CUSTOM_BASE_BT_HCI_ERR_SCO_INTERVAL_REJECTED                      = 28,
    CUSTOM_BASE_BT_HCI_ERR_SCO_AIR_MODE                               = 29,
    CUSTOM_BASE_BT_HCI_ERR_INVALID_LMP_PARAMETERS                     = 30,
    CUSTOM_BASE_BT_HCI_ERR_UNSPECIFIED                                = 31,
    CUSTOM_BASE_BT_HCI_ERR_UNSUPP_LMP_PARAM                           = 32,
    CUSTOM_BASE_BT_HCI_ERR_ROLE_CHANGE_NOT_ALLOWED                    = 33,
    CUSTOM_BASE_BT_HCI_ERR_LMP_RESPONSE_TIMEOUT                       = 34,
    CUSTOM_BASE_BT_HCI_ERR_LMP_TRANSACTION_COLLISION                  = 35,
    CUSTOM_BASE_BT_HCI_ERR_LMP_PDU_NOT_ALLOWED                        = 36,
    CUSTOM_BASE_BT_HCI_ERR_ENC_MODE_NOT_ACCEPTABLE                    = 37,
    CUSTOM_BASE_BT_HCI_ERR_QOS_NOT_SUPPORTED                          = 38,
    CUSTOM_BASE_BT_HCI_ERR_INSTANT_PASSED                             = 39,
    CUSTOM_BASE_BT_HCI_ERR_PAIR_UNIT_KEY_NO_SUPPORT                   = 40,
    CUSTOM_BASE_BT_HCI_ERR_DIFFERENT_TRANSACTION_COLLISION            = 41,
    CUSTOM_BASE_BT_HCI_ERR_SCM_INSUFFICIENT_RESOURCES                 = 42,
    CUSTOM_BASE_BT_HCI_ERR_QOS_UNACCEPTABLE_PARAMETER                 = 43,
    CUSTOM_BASE_BT_HCI_ERR_QOS_REJECTED                               = 44,
    CUSTOM_BASE_BT_HCI_ERR_CHANNEL_CLASS_NO_SUPPORT                   = 45,
    CUSTOM_BASE_BT_HCI_ERR_INSUFFICIENT_SECURITY                      = 46,
    CUSTOM_BASE_BT_HCI_ERR_PARAM_OUT_OF_MAND_RANGE                    = 47,
    CUSTOM_BASE_BT_HCI_ERR_SCM_NO_LONGER_REQD                         = 48,
    CUSTOM_BASE_BT_HCI_ERR_ROLE_SWITCH_PENDING                        = 49,
    CUSTOM_BASE_BT_HCI_ERR_SCM_PARAM_CHANGE_PENDING                   = 50,
    CUSTOM_BASE_BT_HCI_ERR_RESVD_SLOT_VIOLATION                       = 51,
    CUSTOM_BASE_BT_HCI_ERR_ROLE_SWITCH_FAILED                         = 52,
    CUSTOM_BASE_BT_HCI_ERR_INQUIRY_RESPONSE_DATA_TOO_LARGE            = 53,
    CUSTOM_BASE_BT_HCI_ERR_SP_NOT_SUPPORTED_BY_HOST                   = 54,
    CUSTOM_BASE_BT_HCI_ERR_HOST_BUSY_PAIRING                          = 55,
    CUSTOM_BASE_BT_HCI_ERR_CONN_REJ_NO_SUITABLE_CHANNEL_FOUND         = 56,
    CUSTOM_BASE_BT_HCI_ERR_CONTROLLER_BUSY                            = 57,
    CUSTOM_BASE_BT_HCI_ERR_UNNACEPTABLE_CONN_PARAMETERS               = 58,
    CUSTOM_BASE_BT_HCI_ERR_DIRECTED_ADVERTISING_TIMEOUT               = 59,
    CUSTOM_BASE_BT_HCI_ERR_CONN_TERMINATED_DUE_TO_MIC_FAILURE         = 60,
    CUSTOM_BASE_BT_HCI_ERR_CONNECTION_FAILED_TO_BE_ESTABLISHED        = 61,
    CUSTOM_BASE_BT_HCI_ERR_MAC_CONNECTION_FAILED                      = 62,
    CUSTOM_BASE_BT_HCI_ERR_COARSE_CLOCK_ADJUST_REJECTED               = 63,
    CUSTOM_BASE_BT_HCI_ERR_TYPE0_SUBMAP_NOT_DEFINED                   = 64,
    CUSTOM_BASE_BT_HCI_ERR_UNKNOWN_ADVERTISER_IDENTIFIER              = 65,
    CUSTOM_BASE_BT_HCI_ERR_LIMIT_REACHED                              = 66,
    CUSTOM_BASE_BT_HCI_ERR_OPERATION_CANCELLED_BY_HOST                = 67,
    CUSTOM_BASE_BT_HCI_ERR_UNRECOGNISED                               = 68,
} custom_base_bt_hci_result_e;
/**
 * @Description:  ASE交互过程的结果返回
 */
typedef enum {
    CUSTOM_GATT_ASCS_ASE_RESULT_SUCCESS = 0x00,
    CUSTOM_GATT_ASCS_ASE_RESULT_UNSUPPORTED_AUDIO_CAPABILITIES = 0x06,
    CUSTOM_GATT_ASCS_ASE_RESULT_UNSUPPORTED_CONFIGURATION_PARAMETER_VALUE = 0x07,
    CUSTOM_GATT_ASCS_ASE_RESULT_REJECTED_CONFIGURATION_PARAMETER_VALUE = 0x08,
    CUSTOM_GATT_ASCS_ASE_RESULT_INVALID_CONFIGURATION_PARAMETER_VALUE = 0x09,
    CUSTOM_GATT_ASCS_ASE_RESULT_UNSUPPORTED_METADATA = 0x0A,
    CUSTOM_GATT_ASCS_ASE_RESULT_REJECTED_METADATA = 0x0B,
    CUSTOM_GATT_ASCS_ASE_RESULT_INVALID_METADATA = 0x0C,
    CUSTOM_GATT_ASCS_ASE_RESULT_INSUFFICIENT_RESOURCES = 0x0D,
    CUSTOM_GATT_ASCS_ASE_RESULT_UNSPECIFIED_ERROR = 0x0E
} custom_base_bt_bap_ase_control_result_e;
/**
 * @Description:  ASE enable的AUDIO CONTEXT枚举定义
 */
typedef enum {
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_UNKNOWN         = 0x0000,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_UNSPECIFIED     = 0x0001,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_CONVERSATIONAL  = 0x0002,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_MEDIA           = 0x0004,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_GAME            = 0x0008,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_INSTRUCTIONAL   = 0x0010,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_VOICE_ASSISTANT = 0x0020,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_LIVE            = 0x0040,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_SOUND_EFFECTS   = 0x0080,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_NOTIFICATIONS   = 0x0100,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_RINGTONE        = 0x0200,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_ALERTS          = 0x0400,
    CUSTOM_GATT_ASCS_ASE_AUDIO_CONTEXT_TYPE_EMERGENCY_ALARM = 0x0800
} custom_base_bt_bap_audio_context_e;
/**
 * @Description:  建立CIS完成后，需要上报这些参数 */
typedef struct {
    uint16_t maxPduMtoS;
    uint16_t maxPduStoM;
    uint16_t isoInterval;
    uint8_t  nse;
    uint8_t  bnMtoS;
    uint8_t  bnStoM;
    uint8_t  ftMtoS;
    uint8_t  ftStoM;
} custom_base_bt_bap_cis_established_pram_report_t;
/**
 * @Description:  相对重要的LEA的特性的UUID */
typedef enum{
    CUSTOM_CHAR_MEDIA_CONTROL_POINT = 0x2BA4,
    CUSTOM_CHAR_MEDIA_STATE = 0x2BA3,
    CUSTOM_CHAR_VOLUME_STATE = 0x2B7D,
    CUSTOM_CHAR_VOLUME_FLAGS = 0x2B7F,
    CUSTOM_CHAR_TMAP_ROLE = 0x2B51,
    CUSTOM_CHAR_SINK_PAC = 0x2BC9,
} custom_base_bt_characteristic_uuid_e;
/**
 * @Description: VCP交互中，gatt反馈的错误码 */
  typedef enum {
    CUSTOM_GATT_SERVER_OPCODE_SUCCESS = 0x1,
    CUSTOM_GATT_VCS_SERVER_ERR_OPCODE_NOT_SUPPORTED = 0x81,
    CUSTOM_GATT_VCS_SERVER_ERR_INVALID_CHANGE_COUNTER = 0x80
} custom_base_bt_vcp_result_e;
/**
 * @Description: 手机返回给耳机 当前的媒体状态 media state */
typedef enum {
    CUSTOM_MEDIA_SERVER_STATE_INACTIVE,
    CUSTOM_MEDIA_SERVER_STATE_PLAYING,
    CUSTOM_MEDIA_SERVER_STATE_PAUSED,
    CUSTOM_MEDIA_SERVER_STATE_SEEKED
} custom_base_bt_media_state_e;
/**
 * @Description:  LE 广播 可以分为多个组，LE广播控制器 依次 执行这些广播（如果执行了start）
 */
typedef enum
{
    CUSTOM_USER_INUSE = 0,
    CUSTOM_USER_ALL = CUSTOM_USER_INUSE,
    CUSTOM_USER_STUB,
    CUSTOM_USER_GFPS,
    CUSTOM_USER_SWIFT,
    CUSTOM_USER_GSOUND,
    CUSTOM_USER_AI,
    CUSTOM_USER_INTERCONNECTION,
    CUSTOM_USER_TILE,
    CUSTOM_USER_OTA,
    CUSTOM_USER_BLE_AUDIO,
    CUSTOM_USER_SPOT,
    CUSTOM_USER_BLE_CUSTOMER_0,
    CUSTOM_USER_BLE_CUSTOMER_1,
    CUSTOM_USER_FASTPAIR,
    CUSTOM_USER_VIVO_FASTPAIR_EXT,
    CUSTOM_USER_BLE_DEMO0,
    CUSTOM_USER_BLE_DEMO1,
    CUSTOM_BLE_ADV_USER_NUM,
} custom_base_bt_ble_adv_user_e;
typedef enum {
    CUSTOM_IBRT_CONN_CALL_HANGUP          = 0X0010,
    CUSTOM_IBRT_CONN_CALL_INCOMING        = 0X0020,
    CUSTOM_IBRT_CONN_CALL_OUTGOING        = 0X0040,
    CUSTOM_IBRT_CONN_CALL_ACTIVE          = 0X0080,
    CUSTOM_IBRT_CONN_CALL_HELD            = 0X0100,
    CUSTOM_IBRT_CONN_CALL_MULTIPLE        = 0X0200,
} custom_ibrt_conn_call_state;
typedef enum {
    CUSTOM_BT_NOT_READY_STATE               = 0,
    CUSTOM_BT_IDLE_STATE                    = 1,
    CUSTOM_BT_MEDIA_PLAYING_STATE           = 2,
    CUSTOM_BT_CALL_INCOMING                 = 3,
    CUSTOM_BT_CALL_ACTIVE_STATE             = 4,
    CUSTOM_BT_3WAY_INCOMING_STATE           = 5,
    CUSTOM_BT_3WAY_ON_HELD_STATE            = 6,
} custom_ibrt_conn_main_state;
typedef enum {
    VIVO_BASE_AUDIO_CODEC_TYPE_UNKNOW = 0,
    VIVO_BASE_AUDIO_CODEC_TYPE_SBC = 1,
    VIVO_BASE_AUDIO_CODEC_TYPE_AAC = 2,
    VIVO_BASE_AUDIO_CODEC_TYPE_LDAC = 3,
    VIVO_BASE_AUDIO_CODEC_TYPE_LHDC = 4,
} vivo_base_audio_codec_type_e;
typedef enum
{
    /*! Call States */
    CUSTOM_BT_HFP_STATE_CALL_NONE                             = 0x0000,
    CUSTOM_BT_HFP_STATE_CALL_HANGUP                           = 0x0010,
    CUSTOM_BT_HFP_CALL_INCOMING                               = 0x0020,
    CUSTOM_BT_HFP_STATE_CALL_OUTGOING                         = 0x0040,
    CUSTOM_BT_HFP_STATE_CALL_ACTIVE                           = 0x0080,
    CUSTOM_BT_HFP_STATE_CALL_HELD                             = 0x0100,
    CUSTOM_BT_HFP_STATE_CALL_MULTIPARTY                       = 0x0200,
    CUSTOM_BT_HFP_STATE_ERRO                                  = 0xffff,
} custom_base_bt_hfp_call_state_e;
/**
  @brief 将大端地址转为一般标准蓝牙地址
  @param[in]addr:custom_base_bt_std_addr_t*
  @param[in]btaddr:big endian addr
  @param[in]
  @return
*/
void custom_base_big_endian_to_bdaddr(custom_base_bt_std_addr_t* addr, const uint8_t* btaddr);
/**
  @brief 将小端地址转为一般标准蓝牙地址
  @param[in]addr:custom_base_bt_std_addr_t*
  @param[in]btaddr:little endian addr
  @param[in]
  @return
*/
void custom_base_little_endian_to_bdaddr(custom_base_bt_std_addr_t* addr, const uint8_t* btaddr);
/*!
  @brief 将一般标准蓝牙地址转化为大端对齐
  @param[in]*addr,目标蓝牙地址的指针 *btaddr大端对齐蓝牙地址
  @param[in]
  @param[in]
  @return
*/
void custom_base_bdaddr_to_big_endian(const custom_base_bt_std_addr_t* addr,uint8_t* btaddr);
/*!
  @brief 将一般标准蓝牙地址转化为小端对齐
  @param[in]*addr,目标蓝牙地址的指针 *btaddr小端对齐蓝牙地址
  @param[in]
  @param[in]
  @return
*/
void custom_base_bdaddr_to_little_endian(const custom_base_bt_std_addr_t* addr,uint8_t* btaddr);
/*!
  @brief 将bt_bdaddr_t格式的地址转换成vivo定义的le蓝牙地址的结构体
  @param[in]*src:bt_bdaddr_t格式地址指针,大端对齐 *dst:vivo定义的地址结构体
  @param[in]bt_bdaddr_t:小端对齐地址
  @param[in]
  @return
*/
void convert_bt_little_addr_to_vivo_addr(const bt_bdaddr_t *src, custom_base_bt_std_addr_t *dst);
#ifdef __cplusplus
}
#endif
#endif//__PLATFORM_BT_TYPES_H__
