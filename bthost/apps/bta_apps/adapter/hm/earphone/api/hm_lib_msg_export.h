#ifndef __HM_LIB_MSG_EXPORT_H__
#define __HM_LIB_MSG_EXPORT_H__

/**
 * @file hm_lib_msg.h
 * @brief Harman Library Message Definitions
 * @version 1.0
 * @date 2025-12-16
 */

#include <stdint.h>

/**
 * @brief Harman Library Message Structure
 */
typedef struct
{
    uint16_t    id;         /**< Message ID */
    uint16_t    reserved;   /**< Reserved */

    uint32_t    param0;     /**< Parameter 0 */
    uint32_t    param1;     /**< Parameter 1 */
    uint32_t    param2;     /**< Parameter 2 */
    uint32_t    param3;     /**< Parameter 3 */
} __attribute__((packed)) hm_lib_message_t;


#define HM_LIB_MSG_SYS          0x00
#define HM_LIB_MSG_BATTERY      0x01
#define HM_LIB_MSG_WEAR         0x02
#define HM_LIB_MSG_KEY          0x03
#define HM_LIB_MSG_BT           0x04
#define HM_LIB_MSG_AURACAST     0x05
#define HM_LIB_MSG_USB          0x06
#define HM_LIB_MSG_GEMINI       0x07
#define HM_LIB_MSG_LED          0x08
#define HM_LIB_MSG_APP          0x09
#define HM_LIB_MSG_LEA          0x0A
#define HM_LIB_MSG_BLE          0x0B
#define HM_LIB_MSG_SILENT_NOW   0x0C
#define HM_LIB_MSG_BES_ADC      0x0D
#define HM_LIB_MSG_STANDBY      0x0E
#define HM_LIB_MSG_AUTOPLAY     0x0F

/**
 * @brief Harman Library Message IDs
 */
typedef enum
{
    /**
     * @brief System probe done
     * 
     * @details Sent when Harman Library and Harman Adapter initialization is complete,
     * indicating that all instances have been successfully created.
     * Upon receiving this message, the Harman Library will start its internal timer.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SYS_PROBE_DONE               = HM_LIB_MSG_SYS << 8 | 0x00,

    /**
     * @brief System startup done
     * 
     * @details Sent when the SDK initialization is complete, indicating that
     * the system starts running.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SYS_STARTUP_DONE             = HM_LIB_MSG_SYS << 8 | 0x01,

    /**
     * @brief System heartbeat 1s
     * 
     * @param param0 Heartbeat count
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SYS_HEARTBEAT_1S             = HM_LIB_MSG_SYS << 8 | 0x02,

    /**
     * @brief power on normal mode
     * 
     * @param param0 power on mode (refer to hm_lib_pwron_mode_e).
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SYS_PWRON_MODE                 = HM_LIB_MSG_SYS << 8 | 0x03,

    /**
     * @brief SYSTEM mode
     * 
     * @param param0 [bit7:bit0] system mode
     *                   - HM_LIB_SYS_NORMAL:               Normal mode without AUX IN and USB Audio
     *                   - HM_LIB_SYS_NORMAL_AUX_IN:        Normal mode with AUX IN 
     *                   - HM_LIB_SYS_SILENT_NOW:           Silent Now mode without AUX IN and USB Audio
     *                   - HM_LIB_SYS_DUT:                  DUT mode
     *                   - HM_LIB_SYS_OFF:                  Off mode
     *                   - HM_LIB_SYS_NORMAL_USB_AUDIO:     Normal mode with USB Audio
     *                   - HM_LIB_SYS_SILENT_NOW_USB_AUDIO: Silent Now mode with USB Audio
     *                   - HM_LIB_SYS_NONE:                 None
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SYS_MODE                    = HM_LIB_MSG_SYS << 8 | 0x07,

    /**
     * @brief Battery charger in/out
     * 
     * @param param0 [bit7:bit0] Charger in/out status
     *                   - HM_LIB_BATTERY_CHARGER_PLUG_OUT: Charger unplugged
     *                   - HM_LIB_BATTERY_CHARGER_PLUG_IN:  Charger plugged in
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BATTERY_CHARGER_IN_OUT       = HM_LIB_MSG_BATTERY << 8 | 0x00,

    /**
     * @brief Battery charger state update
     * 
     * @param param0 [bit7:bit0] Charger state
     *                   - HM_LIB_BATTERY_CHARGER_STATE_OFF:  Charger off
     *                   - HM_LIB_BATTERY_CHARGER_STATE_ON:   Charger on
     *                   - HM_LIB_BATTERY_CHARGER_STATE_FULL: Charger full
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BATTERY_CHARGER_STATE_UPDATE = HM_LIB_MSG_BATTERY << 8 | 0x01,

    /**
     * @brief Battery percent update
     * 
     * @param param0 [bit7:bit0] Battery percentage, value range: 0 to 100
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BATTERY_PERCENT_UPDATE       = HM_LIB_MSG_BATTERY << 8 | 0x02,

    /**
     * @brief Battery low alarm
     * 
     * @param param0 [bit7:bit0] Alarm type
     *                   - HM_LIB_BATTERY_LOW_VOLTAGE_ALARM:      Low voltage alarm
     *                   - HM_LIB_BATTERY_CRITICAL_VOLTAGE_ALARM: Critical voltage alarm
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BATTERY_REPORT_ALARM         = HM_LIB_MSG_BATTERY << 8 | 0x03,

    /**
     * @brief Wear state update
     * 
     * @param param0 [bit7:bit0] Wear state
     *                   - HM_LIB_WEAR_DOWN: Wear down
     *                   - HM_LIB_WEAR_UP:   Wear up
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_WEAR_STATE_UPDATE            = HM_LIB_MSG_WEAR << 8 | 0x00,

    /**
     * @brief Key event
     * 
     * @param param0 Key ID (refer to hm_lib_key_id_e).
     * @param param1 Key event (refer to hm_lib_key_event_e)
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_KEY_EVENT                    = HM_LIB_MSG_KEY << 8 | 0x00,

    /**
     * @brief Key function
     * 
     * @param param0 [bit15:bit0]  Key ID (refer to hm_lib_key_id_e).
     *                             Bit flags, supports combination keys.
     *               [bit31:bit16] Key function (refer to hm_lib_key_func_e).
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_KEY_FUNC                     = HM_LIB_MSG_KEY << 8 | 0x01,

    /**
     * @brief BT enabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_ENABLED                    = HM_LIB_MSG_BT << 8 | 0x00,

    /**
     * @brief BT disabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_DISABLED                   = HM_LIB_MSG_BT << 8 | 0x01,

    /**
     * @brief BT entry pairing
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_ENTRY_PAIRING             = HM_LIB_MSG_BT << 8 | 0x02,

    /**
     * @brief BT exit pairing
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_EXIT_PAIRING              = HM_LIB_MSG_BT << 8 | 0x03,

    /**
     * @brief BT entry reconnecting
     * 
     * @param param0 addr
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_ENTRY_RECONNECTING        = HM_LIB_MSG_BT << 8 | 0x04,

    /**
     * @brief BT exit reconnecting
     * 
     * @param param0 addr 
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_EXIT_RECONNECTING         = HM_LIB_MSG_BT << 8 | 0x05,

    /**
     * @brief BT connected
     * 
     * @details Sent when A2DP or HFP profile is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CONNECTED                 = HM_LIB_MSG_BT << 8 | 0x06,

    /**
     * @brief BT disconnected
     * 
     * @details Sent when both A2DP and HFP profiles are disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_DISCONNECTED              = HM_LIB_MSG_BT << 8 | 0x07,
    /**
     * @brief BT pairing mode changed
     * @param param0 hm_lib_bt_mode_t 
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_MODE_CHANGED              = HM_LIB_MSG_BT << 8 | 0x08,   /**< BT mode changed */
    /**
     * @brief BT new device paired
     * @param param0 packed_addr = (btAddr[5] << 24) | (btAddr[4] << 16) | (btAddr[3] << 8) | btAddr[2]; 
     * @param param1 addr_low = (btAddr[1] << 8) | btAddr[0];
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_NEW_DEVICE_PAIRED         = HM_LIB_MSG_BT << 8 | 0x09,   /**< New BT pairing device added */
    /**
     * @brief BT ACL connected
     * @param param0 packed_addr = (btAddr[5] << 24) | (btAddr[4] << 16) | (btAddr[3] << 8) | btAddr[2]; 
     * @param param1 addr_low = (btAddr[1] << 8) | btAddr[0];
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_ACL_CONNECTED             = HM_LIB_MSG_BT << 8 | 0x0A,   /**< BT ACL connected */
    /**
     * @brief BT ACL disconnected
     * @param param0 packed_addr = (btAddr[5] << 24) | (btAddr[4] << 16) | (btAddr[3] << 8) | btAddr[2]; 
     * @param param1 addr_low = (btAddr[1] << 8) | btAddr[0];
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_ACL_DISCONNECTED           = HM_LIB_MSG_BT << 8 | 0x0B,   /**< BT ACL disconnected */

    HM_LIB_MSG_BT_REQUEST_PAIR              = HM_LIB_MSG_BT << 8 | 0x0C,   /**< Request to enter BT pairing mode */

    /**
     * @brief BT media connected
     * 
     * @details Sent when A2DP Profile is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_MEDIA_CONNECTED           = HM_LIB_MSG_BT << 8 | 0x10,

    /**
     * @brief BT media disconnected
     * 
     * @details Sent when A2DP Profile is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_MEDIA_DISCONNECTED        = HM_LIB_MSG_BT << 8 | 0x11,

    /**
     * @brief BT media state update
     *
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Media state
     *                  - HM_LIB_BT_MEDIA_STATE_START_STREAMING:   Start streaming
     *                  - HM_LIB_BT_MEDIA_STATE_SUSPEND_STREAMING: Suspend streaming
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_MEDIA_STATE_UPDATE        = HM_LIB_MSG_BT << 8 | 0x12,

    /**
     * @brief BT call connected
     * 
     * @details Sent when HFP Profile is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CALL_CONNECTED            = HM_LIB_MSG_BT << 8 | 0x20,

    /**
     * @brief BT call disconnected
     * 
     * @details Sent when HFP Profile is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CALL_DISCONNECTED         = HM_LIB_MSG_BT << 8 | 0x21,

    /**
     * @brief BT call state update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Call state
     *                  - HM_LIB_BT_CALL_STATE_START_STREAMING:   Start streaming
     *                  - HM_LIB_BT_CALL_STATE_SUSPEND_STREAMING: Suspend streaming
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CALL_STATE_UPDATE         = HM_LIB_MSG_BT << 8 | 0x22,

    /**
     * @brief BT call indicator update (HFP +CIEV: call/callsetup/callheld)
     *
     * @details Sent when AG reports call, callsetup, or callheld indicator change.
     *          Use this to determine if ANY call activity exists for ANC mic switching.
     *
     * @param param0 Connection handle (connhdl)
     * @param param1 Indicator type
     * @param param2 Indicator value
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CALL_UPDATE = HM_LIB_MSG_BT << 8 | 0x23,

    /**
     * @brief BT control connected
     * 
     * @details Sent when AVRCP Profile is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CONTROL_CONNECTED         = HM_LIB_MSG_BT << 8 | 0x30,

    /**
     * @brief BT control disconnected
     * 
     * @details Sent when AVRCP Profile is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CONTROL_DISCONNECTED      = HM_LIB_MSG_BT << 8 | 0x31,

    /**
     * @brief BT control volume update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Volume level
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CONTROL_VOLUME_UPDATE    = HM_LIB_MSG_BT << 8 | 0x32,

    /**
     * @brief BT control playback state update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Playback state
     *                  - HM_LIB_BT_PLAYBACK_STATE_STOPPED: Stopped
     *                  - HM_LIB_BT_PLAYBACK_STATE_PLAYING: Playing
     *                  - HM_LIB_BT_PLAYBACK_STATE_PAUSED:  Paused
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BT_CONTROL_PLAYBACK_STATE_UPDATE     = HM_LIB_MSG_BT << 8 | 0x33,

    /**
     * @brief LEA enabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_ENABLED                  = HM_LIB_MSG_LEA << 8 | 0x01,

    /**
     * @brief LEA disabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_DISABLED                 = HM_LIB_MSG_LEA << 8 | 0x02,

    /**
     * @brief LEA entry pairing
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_ENTRY_PAIRING            = HM_LIB_MSG_LEA << 8 | 0x03,

    /**
     * @brief LEA exit pairing
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_EXIT_PAIRING             = HM_LIB_MSG_LEA << 8 | 0x04,

    /**
     * @brief LEA entry reconnecting
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_ENTRY_RECONNECTING       = HM_LIB_MSG_LEA << 8 | 0x05,

    /**
     * @brief LEA exit reconnecting
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_EXIT_RECONNECTING        = HM_LIB_MSG_LEA << 8 | 0x06,

    /**
     * @brief LEA connected
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CONNECTED                = HM_LIB_MSG_LEA << 8 | 0x07,

    /**
     * @brief LEA disconnected
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_DISCONNECTED             = HM_LIB_MSG_LEA << 8 | 0x08,

    /**
     * @brief LEA media connected
     * 
     * @details Sent when LEA Media Control Profile (MCP) is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_MEDIA_CONNECTED          = HM_LIB_MSG_LEA << 8 | 0x09,

    /**
     * @brief LEA media disconnected
     * 
     * @details Sent when LEA Media Control Profile (MCP) is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_MEDIA_DISCONNECTED       = HM_LIB_MSG_LEA << 8 | 0x0A,

    /**
     * @brief LEA media state update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Media state
     *                  - HM_LIB_LEA_MEDIA_STATE_INACTIVE: Inactive
     *                  - HM_LIB_LEA_MEDIA_STATE_PLAYING:  Playing
     *                  - HM_LIB_LEA_MEDIA_STATE_PAUSED:   Paused
     *                  - HM_LIB_LEA_MEDIA_STATE_SEEKING:  Seeking
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_MEDIA_STATE_UPDATE       = HM_LIB_MSG_LEA << 8 | 0x0B,

    /**
     * @brief LEA call connected
     * 
     * @details Sent when LEA Call Control Profile (CCP) is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CALL_CONNECTED           = HM_LIB_MSG_LEA << 8 | 0x0C,

    /**
     * @brief LEA call disconnected
     * 
     * @details Sent when LEA Call Control Profile (CCP) is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CALL_DISCONNECTED        = HM_LIB_MSG_LEA << 8 | 0x0D,

    /**
     * @brief LEA call state update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Call state
     *                  - HM_LIB_LEA_CALL_STATE_INCOMING: Incoming
     *                  - HM_LIB_LEA_CALL_STATE_DIALING:  Dialing
     *                  - HM_LIB_LEA_CALL_STATE_ALERTING: Alerting
     *                  - HM_LIB_LEA_CALL_STATE_ACTIVE:   Active
     *                  - HM_LIB_LEA_CALL_STATE_LOCALLY_HELD: Locally held
     *                  - HM_LIB_LEA_CALL_STATE_REMOTELY_HELD: Remotely held
     *                  - HM_LIB_LEA_CALL_STATE_LOCALLY_AND_REMOTELY_HELD: Locally and remotely held
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CALL_STATE_UPDATE        = HM_LIB_MSG_LEA << 8 | 0x0E,

    /**
     * @brief LEA control connected
     * 
     * @details Sent when LEA Media Control Profile (MCP) and Volume Control Profile (VCP) is connected.
     * 
     * @param param0 [bit7:bit0] Device ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CONTROL_CONNECTED        = HM_LIB_MSG_LEA << 8 | 0x0F,

    /**
     * @brief LEA control disconnected
     * 
     * @details Sent when LEA Media Control Profile (MCP) or Volume Control Profile (VCP) is disconnected.
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CONTROL_DISCONNECTED     = HM_LIB_MSG_LEA << 8 | 0x10,

    /**
     * @brief LEA control volume update
     * 
     * @param param0 [bit7:bit0] Device ID
     *               [bit15:bit8] Volume level
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_LEA_CONTROL_VOLUME_UPDATE    = HM_LIB_MSG_LEA << 8 | 0x11,

     /*=========================================================================
     * App Communication Group [0x0800 ~ 0x08FF]
     *=========================================================================*/

    /**
     * @brief App data received via BLE GATT
     * 
     * @details Sent when HLS protocol data is received from JBL App.
     * This triggers async processing of the received data.
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Pointer to data buffer (hm_app_data_buf_t*)
     * @param param2 Data length
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_DATA_RX                  = HM_LIB_MSG_BLE << 8 | 0x01,

    /**
     * @brief JBL App connected
     * 
     * @details Sent when first JBL App successfully connects and activates
     * the protocol channel. Only one App can be active at a time.
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_CONNECTED                = HM_LIB_MSG_BLE << 8 | 0x02,

    /**
     * @brief JBL App disconnected
     * 
     * @details Sent when the active JBL App disconnects.
     * After this, another App can become the active connection.
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_DISCONNECTED             = HM_LIB_MSG_BLE << 8 | 0x03,

    /**
     * @brief App datapath connected
     * 
     * @details Sent when TX CCCD is enabled, indicating datapath is ready.
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_DATAPATH_CONNECTED       = HM_LIB_MSG_BLE << 8 | 0x04,

    /**
     * @brief App datapath disconnected
     * 
     * @details Sent when TX CCCD is disabled or connection closed.
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_DATAPATH_DISCONNECTED    = HM_LIB_MSG_BLE << 8 | 0x05,

    /**
     * @brief JBL Dongle connected
     * 
     * @details Sent when JBL Dongle connects. Dongle has independent
     * channel from App and can be connected simultaneously.
     * 
     * @param param0 Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_DONGLE_CONNECTED             = HM_LIB_MSG_BLE << 8 | 0x10,

    /**
     * @brief JBL Dongle disconnected
     * 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_DONGLE_DISCONNECTED          = HM_LIB_MSG_BLE << 8 | 0x11,

    /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 peer_addr_packed = (addr->address[5] << 24) | (addr->address[4] << 16) | (addr->address[3] << 8) | addr->address[2];
     * @param param2 peer_addr_packed2 = (addr->address[1] << 8) | addr->address[0];
     * @param param3 addr type
     */
    HM_LIB_MSG_BLE_CONNECTED                = HM_LIB_MSG_BLE << 8 | 0x14,   /**< BLE link connected */
        /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 peer_addr_packed = (addr->address[5] << 24) | (addr->address[4] << 16) | (addr->address[3] << 8) | addr->address[2];
     * @param param2 peer_addr_packed2 = (addr->address[1] << 8) | addr->address[0];
     * @param param3 reason code
     */
    HM_LIB_MSG_BLE_DISCONNECTED             = HM_LIB_MSG_BLE << 8 | 0x15,   /**< BLE link disconnected */
    /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     *               [bit31:bit16] MTU size
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BLE_MTU_EXCHANGE             = HM_LIB_MSG_BLE << 8 | 0x16,   /**< BLE MTU exchange done */
    /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 peer_addr_packed = (addr->address[5] << 24) | (addr->address[4] << 16) | (addr->address[3] << 8) | addr->address[2];
     * @param param2 peer_addr_packed2 = (addr->address[1] << 8) | addr->address[0];
     * @param param3 Reserved
     */
    HM_LIB_MSG_BLE_PAIRING_DONE             = HM_LIB_MSG_BLE << 8 | 0x17,   /**< BLE pairing done */
    /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     * @param param1 peer_addr_packed = (addr->address[5] << 24) | (addr->address[4] << 16) | (addr->address[3] << 8) | addr->address[2];
     * @param param2 peer_addr_packed2 = (addr->address[1] << 8) | addr->address[0];
     * @param param3 is_encrypted
     */
    HM_LIB_MSG_BLE_ENCRYPT                  = HM_LIB_MSG_BLE << 8 | 0x18,
    /** 
     * @param param0 [bit15:bit0]  Connection handle (connhdl)
     *               [bit31:bit16] connection interval
     * @param param1 [bit15:bit0]  connection latency
     *               [bit31:bit16] supervision timeout
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BLE_CONN_PARAM_UPDATED       = HM_LIB_MSG_BLE << 8 | 0x19,   /**< BLE connection parameters updated */
    /** 
     * @param param0 [bit15:bit0] Connection handle (connhdl)
     *               [bit31:bit16] cccd value
     * @param param1 [bit15:bit0] hm_gatt_char_e
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BLE_GATT_CCCD_CHANGED        = HM_LIB_MSG_BLE << 8 | 0x1A,   /**< BLE APP GATT CCCD changed */

    /** 
    * @param param0 [bit15:bit0] Connection handle (connhdl)
    * @param param1 peer_addr_packed = (addr->address[5] << 24) | (addr->address[4] << 16) | (addr->address[3] << 8) | addr->address[2];
    * @param param2 peer_addr_packed2 = (addr->address[1] << 8) | addr->address[0];
    * @param param3 Reserved
    */
    HM_LIB_MSG_BLE_REQUEST_PAIR             = HM_LIB_MSG_BLE << 8 | 0x1B,   /**< Adapter request pair */

    /**
     * @brief Auracast enabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_ENABLED             = HM_LIB_MSG_AURACAST << 8 | 0x00,

    /**
     * @brief Auracast disabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_DISABLED            = HM_LIB_MSG_AURACAST << 8 | 0x01,

    /**
     * @brief Auracast entry scan
     * 
     * @details Entry scanning for Auracast broadcast sources.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_ENTRY_SCAN          = HM_LIB_MSG_AURACAST << 8 | 0x02,

    /**
     * @brief Auracast exit scan
     * 
     * @details Exit scanning for Auracast broadcast sources.
     * 
     * @param param0 [bit15:bit0] scan result
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_EXIT_SCAN           = HM_LIB_MSG_AURACAST << 8 | 0x03,

    /**
     * @brief Auracast entry sync
     * 
     * @details Sync to an Auracast broadcast source.
     * 
     * @param param0 [bit15:bit0] Source ID
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_ENTRY_SYNC          = HM_LIB_MSG_AURACAST << 8 | 0x04,

    /**
     * @brief Auracast exit sync
     * 
     * @details Stop syncing to an Auracast broadcast source.
     * 
     * @param param0 Exit result
     * @param param1 (uint32_t)(hm_auracast_group_info_t *) heap pointer
     * @param param2 Source ID
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_EXIT_SYNC           = HM_LIB_MSG_AURACAST << 8 | 0x05,

    /**
     * @brief Auracast stream state update
     * 
     * @param param0 (uint32_t)(hm_auracast_group_info_t *) heap pointer
     * @param param1 Stream state
     *                  - HM_LIB_AURACAST_STREAM_STATE_START: Start streaming
     *                  - HM_LIB_AURACAST_STREAM_STATE_STOP:  Stop streaming
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_STREAM_STATE_UPDATE = HM_LIB_MSG_AURACAST << 8 | 0x06,

    /**
     * @brief Auracast group info update (EA scan result)
     *
     * @details Adapt layer allocates hm_auracast_group_info_t via malloc,
     *          fills it, and passes the pointer in param0.
     *          Harman copies the data and free()'s the buffer.
     *
     * @param param0 (uint32_t)(hm_auracast_group_info_t *) heap pointer
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_GROUP_INFO_UPDATE    = HM_LIB_MSG_AURACAST << 8 | 0x07,

    /**
     * @brief Auracast PA BASE update (subgroup info from PA sync)
     *
     * @details Adapt layer allocates hm_auracast_pa_base_update_t via malloc,
     *          parses BASE Level 2 (codec, sample_rate) per subgroup,
     *          and passes the pointer in param0.
     *          Harman copies the data and free()'s the buffer.
     *
     * @param param0 (uint32_t)(hm_auracast_pa_base_update_t *) heap pointer
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AURACAST_PA_BASE_UPDATE       = HM_LIB_MSG_AURACAST << 8 | 0x09,

    /**
     * @brief USB enabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_ENABLED                  = HM_LIB_MSG_USB << 8 | 0x00,

    /**
     * @brief USB disabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_DISABLED                 = HM_LIB_MSG_USB << 8 | 0x01,

    /**
     * @brief USB plugged in
     * 
     * @details Sent when the USB cable is plugged in.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_PLUGGED_IN               = HM_LIB_MSG_USB << 8 | 0x02,

    /**
     * @brief USB plugged out
     * 
     * @details Sent when the USB cable is plugged out.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_PLUGGED_OUT               = HM_LIB_MSG_USB << 8 | 0x03,

    /**
     * @brief USB cable adapter identification result
     * 
     * @details Sent after USB cable insertion is identified as adapter or non-adapter.
     * 
     * @param param0 [bit7:bit0] USB cable type
     *                   - HM_LIB_USB_CABLE_NON_ADAPTER: USB cable is not an adapter
     *                   - HM_LIB_USB_CABLE_ADAPTER:     USB cable is an adapter
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_USB_CABLE_TYPE_UPDATE = HM_LIB_MSG_USB << 8 | 0x04,

    /**
     * @brief USB media connected
     * 
     * @details Sent when the USB sound card is switched to media sound card.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_MEDIA_CONNECTED          = HM_LIB_MSG_USB << 8 | 0x10,

    /**
     * @brief USB media disconnected
     * 
     * @details Sent when the USB sound card is no longer a media sound card.
     *
     * @param param0 [bit7:bit0] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_MEDIA_DISCONNECTED       = HM_LIB_MSG_USB << 8 | 0x11,

    /**
     * @brief USB media state update
     *
     * @param param0 [bit7:bit0] Media state
     *                  - HM_LIB_USB_MEDIA_STATE_START_STREAMING:   Start streaming
     *                  - HM_LIB_USB_MEDIA_STATE_SUSPEND_STREAMING: Suspend streaming
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_MEDIA_STATE_UPDATE       = HM_LIB_MSG_USB << 8 | 0x12,

    /**
     * @brief USB call connected
     * 
     * @details Sent when the USB sound card is switched to voice sound card.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CALL_CONNECTED           = HM_LIB_MSG_USB << 8 | 0x20,

    /**
     * @brief USB call disconnected
     * 
     * @details Sent when the USB sound card is no longer a voice sound card.
     *
     * @param param0 [bit7:bit0] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CALL_DISCONNECTED        = HM_LIB_MSG_USB << 8 | 0x21,

    /**
     * @brief USB call state update
     * 
     * @param param0 [bit7:bit0] Call state
     *                  - HM_LIB_USB_CALL_STATE_START_STREAMING:   Start streaming
     *                  - HM_LIB_USB_CALL_STATE_SUSPEND_STREAMING: Suspend streaming
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CALL_STATE_UPDATE        = HM_LIB_MSG_USB << 8 | 0x22,

    /**
     * @brief USB control connected
     * 
     * @details Sent when USB HID Control is connected.
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CONTROL_CONNECTED         = HM_LIB_MSG_USB << 8 | 0x30,

    /**
     * @brief USB control disconnected
     * 
     * @details Sent when USB HID Control is disconnected.
     * 
     * @param param0 [bit7:bit0] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CONTROL_DISCONNECTED      = HM_LIB_MSG_USB << 8 | 0x31,

    /**
     * @brief USB control volume update
     * 
     * @param param0 [bit7:bit0] Volume level
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_USB_CONTROL_VOLUME_UPDATE    = HM_LIB_MSG_USB << 8 | 0x32,

    /**
     * @brief Gemini enabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_GEMINI_ENABLED               = HM_LIB_MSG_GEMINI << 8 | 0x00,

    /**
     * @brief Gemini disabled
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_GEMINI_DISABLED              = HM_LIB_MSG_GEMINI << 8 | 0x01,
    
    /**
     * @brief Gemini connected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_GEMINI_CONNECTED             = HM_LIB_MSG_GEMINI << 8 | 0x02,
    
    /**
     * @brief Gemini disconnected
     * 
     * @param param0 [bit7:bit0] Disconnect reason
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_GEMINI_DISCONNECTED          = HM_LIB_MSG_GEMINI << 8 | 0x03,

    HM_LIB_MSG_LED_UPDATE                   = HM_LIB_MSG_LED << 8 | 0x00,

    /**
     * @brief APP event
     * 
     * @param param0 APP ID (refer to ).
     * @param param1 APP event (refer to )
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_APP_EVENT                    = HM_LIB_MSG_APP << 8 | 0x00,

    /**
     * @brief APP function
     * 
     * @param param0 feature id, customer/hm_lib/src/application/feature/hm_lib_feature_app/hm_lib_app_protocol.h
     * @param param1 uint8_t * data pointer
     * @param param2 data length
     * @param param3 conhdl if the data is from BLE, otherwise reserved
     */
    HM_LIB_MSG_APP_FUNC                     = HM_LIB_MSG_APP << 8 | 0x01,

    /**
     * @brief silent mode now enter
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SILENT_NOW_ENTER             = HM_LIB_MSG_SILENT_NOW << 8 | 0x00,

    /**
     * @brief silent mode now exit
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_SILENT_NOW_EXIT              = HM_LIB_MSG_SILENT_NOW << 8 | 0x01,

    /**
     * @brief BES ADC 5V IN detected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BES_ADC_5V_IN              = HM_LIB_MSG_BES_ADC << 8 | 0x00,

    /**
     * @brief BES ADC 5V OUT detected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BES_ADC_5V_OUT              = HM_LIB_MSG_BES_ADC << 8 | 0x01,

    /**
     * @brief BES ADC AUX IN detected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BES_ADC_AUX_IN              = HM_LIB_MSG_BES_ADC << 8 | 0x02,


    /**
     * @brief BES ADC AUX OUT detected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BES_ADC_AUX_OUT              = HM_LIB_MSG_BES_ADC << 8 | 0x03,

    /**
     * @brief BES ADC water ingress detected
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_BES_ADC_WATER_INGRESS              = HM_LIB_MSG_BES_ADC << 8 | 0x04,
    /**
     * @brief Standby enter
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_STANDBY_ENTER               = HM_LIB_MSG_STANDBY << 8 | 0x00,

    /**
     * @brief Standby exit
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_STANDBY_EXIT                = HM_LIB_MSG_STANDBY << 8 | 0x01,

    /**
     * @brief Autoplay play
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AUTOPLAY_PLAY                  = HM_LIB_MSG_AUTOPLAY << 8 | 0x00,

    /**
     * @brief Autoplay pause
     * 
     * @param param0 Reserved
     * @param param1 Reserved
     * @param param2 Reserved
     * @param param3 Reserved
     */
    HM_LIB_MSG_AUTOPLAY_PAUSE                 = HM_LIB_MSG_AUTOPLAY << 8 | 0x01,

    /**
     * @brief Message ID boundary
     */
    HM_LIB_MSG_BUTT                         = 0xFFFF,
} hm_lib_msg_id_e;

typedef enum {
    HM_BT_NOT_DISCOVERABLE_NOT_CONNECTABLE = 0,    /**< Not discoverable, not connectable */
    HM_BT_DISCOVERABLE_ONLY = 1,                   /**< Discoverable only, not connectable */
    HM_BT_CONNECTABLE_ONLY = 2,                    /**< Connectable only, not discoverable */
    HM_BT_DISCOVERABLE_CONNECTABLE = 3,            /**< Discoverable + connectable (pairing mode) */
    HM_BT_LIMITED_DISCOVERABLE_CONNECTABLE = 4,    /**< Limited discoverable + connectable (timeout) */
} hm_lib_bt_mode_t;

/**
 * @brief Battery plug status
 */
#define HM_LIB_BATTERY_CHARGER_PLUG_OUT         0   /**< Charger unplugged */
#define HM_LIB_BATTERY_CHARGER_PLUG_IN          1   /**< Charger plugged in */

/**
 * @brief Battery charger state
 */
#define HM_LIB_BATTERY_CHARGER_STATE_OFF        0   /**< Charger off */
#define HM_LIB_BATTERY_CHARGER_STATE_ON         1   /**< Charger on */
#define HM_LIB_BATTERY_CHARGER_STATE_FULL       2   /**< Charger full */

/**
 * @brief USB cable type
 */
#define HM_LIB_USB_CABLE_NON_ADAPTER            0   /**< USB cable is not an adapter */
#define HM_LIB_USB_CABLE_ADAPTER                1   /**< USB cable is an adapter */

/**
 * @brief Battery alarm type
 */
#define HM_LIB_BATTERY_LOW_VOLTAGE_ALARM        1   /**< Low voltage alarm */
#define HM_LIB_BATTERY_CRITICAL_VOLTAGE_ALARM   2   /**< Critical voltage alarm */

/**
 * @brief Wear state
 */
#define HM_LIB_WEAR_STATE_DOWN                  0   /**< Wear down */
#define HM_LIB_WEAR_STATE_UP                    1   /**< Wear up */

/**
 * @brief Key ID definition
 */
typedef enum
{
    HM_LIB_KEY_ID_PWR                           = (1 << 0),     /**< Power key */
    HM_LIB_KEY_ID_VOLUME_UP                     = (1 << 1),     /**< Volume up key */
    HM_LIB_KEY_ID_VOLUME_DOWN                   = (1 << 2),     /**< Volume down key */
    HM_LIB_KEY_ID_PAIR                          = (1 << 3),     /**< Pairing key */
    HM_LIB_KEY_ID_MFB                           = (1 << 4),     /**< Master key */
    HM_LIB_KEY_ID_TOUCH                         = (1 << 5),     /**< Touch */
    HM_LIB_KEY_ID_ANC                           = (1 << 6),     /**< ANC */
    
    HM_LIB_KEY_ID_BUTT                          = 0xFFFF,       /**< Key ID boundary */
} hm_lib_key_id_e;

/**
 * @brief Key event definition
 */
typedef enum
{
    HM_LIB_KEY_EVENT_NONE                       = 0,    /**< No event */
    HM_LIB_KEY_EVENT_DOWN                       = 1,    /**< Down */
    HM_LIB_KEY_EVENT_FIRST_DOWN                 = 2,    /**< First down */
    HM_LIB_KEY_EVENT_CONTINUED_DOWN             = 3,    /**< Continued down */
    HM_LIB_KEY_EVENT_UP                         = 4,    /**< Up */
    HM_LIB_KEY_EVENT_UP_AFTER_LONGPRESS         = 5,    /**< Up after long press */
    HM_LIB_KEY_EVENT_PRELONGPRESS               = 6,    /**< Pre-long press */
    HM_LIB_KEY_EVENT_LONGPRESS                  = 7,    /**< Long press */
    HM_LIB_KEY_EVENT_LONGLONGPRESS              = 8,    /**< Long long press */
    HM_LIB_KEY_EVENT_CLICK                      = 9,    /**< Click */
    HM_LIB_KEY_EVENT_DOUBLECLICK                = 10,   /**< Double click */
    HM_LIB_KEY_EVENT_TRIPLECLICK                = 11,   /**< Triple click */
    HM_LIB_KEY_EVENT_ULTRACLICK                 = 12,   /**< Ultra click */
    HM_LIB_KEY_EVENT_RAMPAGECLICK               = 13,   /**< Rampage click */
    HM_LIB_KEY_EVENT_CLICK_LONGPRESS            = 14,   /**< Click long press */
    HM_LIB_KEY_EVENT_CLICK_LONGLONGPRESS        = 15,   /**< Click long long press */
    HM_LIB_KEY_EVENT_DOUBLECLICK_LONGPRESS      = 16,   /**< Double click long press */
    HM_LIB_KEY_EVENT_DOUBLECLICK_LONGLONGPRESS  = 17,   /**< Double click long long press */

    HM_LIB_KEY_EVENT_SWIPE_UP                   = 50,   /**< Swipe up */
    HM_LIB_KEY_EVENT_SWIPE_DOWN                 = 51,   /**< Swipe down */

    HM_LIB_KEY_EVENT_BUTT                       = 0xFFFF, /**< Key event boundary */
} hm_lib_key_event_e;

/**
 * @brief Key function definition
 */
typedef enum
{
    HM_LIB_KEY_FUNC_NONE,
    HM_LIB_KEY_FUNC_PLAY_PAUSE,                     /* play&pause default right */
    HM_LIB_KEY_FUNC_PLAY_PAUSE_VA, 
    HM_LIB_KEY_FUNC_NEXT_TRACK,                     /* next track */
    HM_LIB_KEY_FUNC_PREVIOUS_TRACK,                 /* previous track */
    HM_LIB_KEY_FUNC_VOLUME_UP,                      /* volume up */
    HM_LIB_KEY_FUNC_VOLUME_UP_CONTINUOUSLY,         
    HM_LIB_KEY_FUNC_VOLUME_DOWN,                    /* volume down */
    HM_LIB_KEY_FUNC_VOLUME_DOWN_CONTINUOUSLY,
    HM_LIB_KEY_FUNC_VOLUME_ADJUST_CONTINUOUSLY_STOP,
    HM_LIB_KEY_FUNC_TALK_THRU_ONOFF,                /* TT default left */
    HM_LIB_KEY_FUNC_ANC_AA,
    HM_LIB_KEY_FUNC_AA_OFF,
    HM_LIB_KEY_FUNC_ANC_OFF,
    HM_LIB_KEY_FUNC_AA_ANC_ONOFF,                   /* AA ANC default left */
    HM_LIB_KEY_FUNC_CALL_ANSWER,                    /* answer call */
    HM_LIB_KEY_FUNC_CALL_HANGUP,                    /* hangup call */
    HM_LIB_KEY_FUNC_CALL_ANSWER_ANOTHER,            /* answer another call */
    HM_LIB_KEY_FUNC_THIRD_CALL_HANGUP_AND_ANSWER,   /* hangup current and switch to another */
    HM_LIB_KEY_FUNC_THIRD_CALL_HOLD_AND_ANSWER,     /* hold current and swith to another */
    HM_LIB_KEY_FUNC_THIRD_CALL_KEEP_AND_REJECT,     /* keep current and reject another */
    HM_LIB_KEY_FUNC_MIC_MUTE_ONOFF,                 /* mute mic     */
    HM_LIB_KEY_FUNC_VOICE_ASSISTANT,
    HM_LIB_KEY_FUNC_TRIGGER_SIRI,                   /* trigger siri */
    HM_LIB_KEY_FUNC_CANCLE_SIRI,                    /* cancle siri  */
    HM_LIB_KEY_FUNC_CANCLE_GVA,
    HM_LIB_KEY_FUNC_CANCLE_GVA_OR_PLAY_PAUSE,
    HM_LIB_KEY_FUNC_GVA_NOTIFICATION,               /* fetch GVA notification */
    HM_LIB_KEY_FUNC_GVA_TALK,
    HM_LIB_KEY_FUNC_GVA_PREPARE,
    HM_LIB_KEY_FUNC_GVA_TALK_DONE,
    HM_LIB_KEY_FUNC_CANCLE_ALEXA,
    HM_LIB_KEY_FUNC_ALEXA_TALK,
    HM_LIB_KEY_FUNC_ALEXA_TALK_DONE,
    HM_LIB_KEY_FUNC_CANCLE_XIAOWEI,
    HM_LIB_KEY_FUNC_XIAOWEI_TALK,
    HM_LIB_KEY_FUNC_BT_PAIRING,                     /* bt pairing   */
    HM_LIB_KEY_FUNC_BT_DISCONNECT_AND_PAIRING,
    HM_LIB_KEY_FUNC_FACTORY_RESET,                  /* factory reset */
    HM_LIB_KEY_FUNC_DUT_MODE,                       /* dut function */
    HM_LIB_KEY_FUNC_OTA,                            /* ota function */
    HM_LIB_KEY_FUNC_VERSION_CHECK,                  /* version check */
    HM_LIB_KEY_FUNC_TWS_CONN,                       /* tws conn     */
    HM_LIB_KEY_FUNC_SILENT_NOW_ONOFF,               /* Enter silent now */
    HM_LIB_KEY_FUNC_SHUTDOWN,                       /* shut down    */
    HM_LIB_KEY_FUNC_CLEAR_TWS,                      /* clear tws info */
    HM_LIB_KEY_FUNC_USB_UPGRADE,                    /* Enter USB upgrade mode (DFU) */
    HM_LIB_KEY_FUNC_ENTER_NORMAL_MODE,              /* Enter Normal mode */
    HM_LIB_KEY_FUNC_AURACAST,
    HM_LIB_KEY_FUNC_ENABLE_SPOT_READ_IDENTIFIER,

    HM_LIB_KEY_FUNC_BUTT = 0xFFFF,                  /**< Key function boundary */
} hm_lib_key_func_e;

typedef enum
{
    HM_LIB_TONE_APPEND_DONE = 1,
    HM_LIB_TONE_REMOVE_DONE = 2,
    HM_LIB_TONE_COMPLETE    = 3,
    HM_LIB_TONE_CLEAR_DONE  = 4,
} hm_lib_tone_msg_type_e;

typedef enum
{
    HM_LIB_WEAR_DOWN    = 1,
    HM_LIB_WEAR_UP      = 2,
} hm_lib_wear_status_e;
typedef enum
{
    HM_LIB_TONE_INVALID     = -1,
    HM_LIB_TONE_POWER_ON    = 0x0,
    HM_LIB_TONE_POWER_OFF,

    HM_LIB_TONE_BT_PAIRING,
    HM_LIB_TONE_BT_CONNECTED,
    HM_LIB_TONE_BT_TWS_CONNECTED,
    HM_LIB_TONE_BT_TWS_DISCONNECTED,
    HM_LIB_TONE_BT_CHARGE_PLEASE,
    HM_LIB_TONE_BT_VOL_MAX,
    HM_LIB_TONE_BT_VOL_MIN,
    HM_LIB_TONE_ANC,

    HM_LIB_TONE_ANC_OFF,
    HM_LIB_TONE_TALK_THROUGH,
    HM_LIB_TONE_TALK_THROUGH_OFF,
    HM_LIB_TONE_A_AWARE,
    HM_LIB_TONE_A_AWARE_OFF,
    HM_LIB_TONE_BT_MIC_MUTE,
    HM_LIB_TONE_BT_MIC_UNMUTE,
    HM_LIB_TONE_BT_CALL_INCOMING_CALL,
    HM_LIB_TONE_WEAR_UP,
    HM_LIB_TONE_FIND_MY_BUDS,

    HM_LIB_TONE_BT_CALL_INCOMING_NUMBER,
    HM_LIB_TONE_BT_MUTE,
    HM_LIB_TONE_BT_PLAY,
    HM_LIB_TONE_BT_PAUSE,
    HM_LIB_TONE_BT_VOL_UP,
    HM_LIB_TONE_BT_VOL_DOWN,

    HM_LIB_TONE_BT_ALEXA_START,
    HM_LIB_TONE_BT_ALEXA_STOP,
    HM_LIB_TONE_BT_ALEXA_NC,

    HM_LIB_TONE_BT_GSOUND_MIC_OPEN,
    HM_LIB_TONE_BT_GSOUND_MIC_CLOSE,
    HM_LIB_TONE_BT_GSOUND_NC,

    HM_LIB_TONE_DUAL_POWER_OFF,
    HM_LIB_TONE_TAP,
    HM_LIB_TONE_BT_SEALING_AUDIO,
    HM_LIB_TONE_NUM_0,
    HM_LIB_TONE_NUM_1,
    HM_LIB_TONE_NUM_2,
    HM_LIB_TONE_NUM_3,
    HM_LIB_TONE_NUM_4,
    HM_LIB_TONE_NUM_5,
    HM_LIB_TONE_NUM_6,
    HM_LIB_TONE_NUM_7,
    HM_LIB_TONE_NUM_8,
    HM_LIB_TONE_NUM_9,

    HM_LIB_TONE_IR_OFF,
    HM_LIB_TONE_SILENT_NOW_ON,
    HM_LIB_TONE_SILENT_NOW_OFF,

    HM_LIB_TONE_ALARM,
    HM_LIB_TONE_ALARM_GROUP1,
    HM_LIB_TONE_ALARM_GROUP2,
    HM_LIB_TONE_ALARM_GROUP3,
    HM_LIB_TONE_ALARM_GROUP4,

    HM_LIB_TONE_READY_TO_SHARE,
    HM_LIB_TONE_SHARING_SUCCESSFUL,
} hm_lib_tone_e;

typedef enum
{
    HM_LIB_MSG_SYS_PWRON_NORMAL     = 0,
    HM_LIB_MSG_SYS_PWRON_SILENT_NOW = 1,
    HM_LIB_MSG_SYS_PWRON_CHARGING   = 2,
    HM_LIB_MSG_SYS_PWRON_DUT        = 3,

    HM_LIB_MSG_SYS_PWRON_OFF        = 4,
}hm_lib_pwron_mode_e;

/**
 * @brief BT media state
 */
#define HM_LIB_BT_MEDIA_STATE_START_STREAMING   0x01    /**< Start streaming */
#define HM_LIB_BT_MEDIA_STATE_SUSPEND_STREAMING 0x00    /**< Suspend streaming */

/**
 * @brief BT call state
 */
#define HM_LIB_BT_CALL_STATE_START_STREAMING    0x01    /**< Start streaming */
#define HM_LIB_BT_CALL_STATE_SUSPEND_STREAMING  0x00    /**< Suspend streaming */

/**
 * @brief BT playback state
 */
#define HM_LIB_BT_PLAYBACK_STATE_STOPPED    0x00    /**< Stopped */
#define HM_LIB_BT_PLAYBACK_STATE_PLAYING    0x01    /**< Playing */
#define HM_LIB_BT_PLAYBACK_STATE_PAUSED     0x02    /**< Paused */

/**
 * @brief LEA Media State
 * 
 * @details The Media State characteristic is used to represent the current state of the media player.
 *          Refer to the Media Control Service (MCS) specification.
 */
#define HM_LIB_LEA_MEDIA_STATE_INACTIVE         0x00    /**< The media player is inactive */
#define HM_LIB_LEA_MEDIA_STATE_PLAYING          0x01    /**< The media player is playing */
#define HM_LIB_LEA_MEDIA_STATE_PAUSED           0x02    /**< The media player is paused */
#define HM_LIB_LEA_MEDIA_STATE_SEEKING          0x03    /**< The media player is seeking */

/**
 * @brief LEA Call State
 * 
 * @details The Call State characteristic is used to represent the current state of the call.
 *          Refer to the Telephone Bearer Service (TBS) specification.
 */
#define HM_LIB_LEA_CALL_STATE_IDLE                      0xFF    /**< No active call (idle / default) */
#define HM_LIB_LEA_CALL_STATE_INCOMING                  0x00    /**< The call is in the incoming state */
#define HM_LIB_LEA_CALL_STATE_DIALING                   0x01    /**< The call is in the dialing state */
#define HM_LIB_LEA_CALL_STATE_ALERTING                  0x02    /**< The call is in the alerting state */
#define HM_LIB_LEA_CALL_STATE_ACTIVE                    0x03    /**< The call is in the active state */
#define HM_LIB_LEA_CALL_STATE_LOCALLY_HELD              0x04    /**< The call is in the locally held state */
#define HM_LIB_LEA_CALL_STATE_REMOTELY_HELD             0x05    /**< The call is in the remotely held state */
#define HM_LIB_LEA_CALL_STATE_LOCALLY_AND_REMOTELY_HELD 0x06    /**< The call is in the locally and remotely held state */

/**
 * @brief Auracast stream state
 */
#define HM_LIB_AURACAST_STREAM_STATE_START      0x01    /**< Start streaming */
#define HM_LIB_AURACAST_STREAM_STATE_STOP       0x00    /**< Stop streaming */

/**
 * @brief USB media state
 */
#define HM_LIB_USB_MEDIA_STATE_START_STREAMING   0x01    /**< Start streaming */
#define HM_LIB_USB_MEDIA_STATE_SUSPEND_STREAMING 0x00    /**< Suspend streaming */

/**
 * @brief USB call state
 */
#define HM_LIB_USB_CALL_STATE_START_STREAMING    0x01    /**< Start streaming */
#define HM_LIB_USB_CALL_STATE_SUSPEND_STREAMING  0x00    /**< Suspend streaming */

/**
 * @brief system state
 */
#define    HM_LIB_SYS_NORMAL                        0x01
#define    HM_LIB_SYS_NORMAL_AUX_IN                 0x02
#define    HM_LIB_SYS_NORMAL_USB_AUDIO              0x03
#define    HM_LIB_SYS_SILENT_NOW                    0x04
#define    HM_LIB_SYS_SILENT_NOW_AUX_IN             0x05
#define    HM_LIB_SYS_SILENT_NOW_USB_AUDIO          0x06
#define    HM_LIB_SYS_DUT                           0x07
#define    HM_LIB_SYS_OFF                           0x08
#define    HM_LIB_SYS_NONE                          0xFF


typedef enum
{
    HM_LIB_APP_FUNC_ANC = 0x0018,
    HM_LIB_APP_FUNC_TT = 0x001A,
    HM_LIB_APP_FUNC_AA = 0x0019,
    HM_LIB_APP_FUNC_ADAPTIVE_ANC = 0x001B,
    HM_LIB_APP_FUNC_AUTO_COMPENSATION = 0x0020,
    HM_LIB_APP_FUNC_PSA_STATUS = 0x0c80,
    HM_LIB_APP_FUNC_PSA_BALANCE = 0x0c81,
    HM_LIB_APP_FUNC_PSA_TOTAL_GAIN_LEVEL = 0x0c82,
    HM_LIB_APP_FUNC_FACTORY_RESET = 0x000f,
    HM_LIB_APP_FUNC_SMART_TALK = 0x002b,
    HM_LIB_APP_FUNC_SIDETONE = 0x0023,

} hm_lib_app_func_e;


#endif /* __HM_LIB_MSG_EXPORT_H__ */
